/**************************************************************************/
/* region_map.hpp                                                         */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiSYCL                               */
/*                https://github.com/SushiSystems/SushiSYCL               */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file region_map.hpp
 * @brief Knows which copies of a buffer's bytes are current and who uses them.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/shared_buffer/byte_range.hpp>
#include <SushiSYCL/shared_buffer/memory_id.hpp>
#include <SushiSYCL/shared_buffer/region_access.hpp>

namespace SushiSYCL::Api
{
    /// @brief Is a type that names who uses bytes of a buffer, copied without a failure.
    template <typename Candidate>
    concept RegionUser = std::is_nothrow_copy_constructible_v<Candidate> &&
                         requires(const Candidate& user, const Candidate& earlier)
    {
        // Whoever waits for this user waits for the earlier one too.
        {
            user.replaces(earlier)
        } -> std::convertible_to<bool>;
        // Nobody has to wait for it any more.
        {
            user.has_ended()
        } -> std::convertible_to<bool>;
    };

    /// @brief Names bytes that a memory lacks and a memory that has them.
    template <RegionUser User>
    struct MissingBytes
    {
            ByteRange bytes;                 /**< Names the bytes. */
            MemoryId source = K_HOST_MEMORY; /**< Names the memory that has them. */
            std::vector<User> behind;        /**< Names those who bring them there. */
    };

    /**
     * @brief Knows, for each byte of a buffer, which copies are current and who uses them.
     *
     * Bytes that are used alike share one region, and a region is cut where an access begins or
     * ends. Its owner's lock guards it.
     */
    template <RegionUser User>
    class RegionMap final
    {
        public:
            /// @brief Knows @p size bytes that no memory holds and nobody uses.
            explicit RegionMap(std::size_t size)
            {
                if (size != 0)
                {
                    regions_.push_back({{0, size}, {}, {}});
                }
            }

            /// @brief Notes that @p memory holds the data from the start on.
            void start_in(MemoryId memory)
            {
                for (Region& region : regions_)
                {
                    region.copies.push_back({memory, std::nullopt});
                }
            }

            /// @brief Lists which of @p bytes the copy in @p memory lacks and where they are; bytes
            /// nobody has written are not missing.
            [[nodiscard]] std::vector<MissingBytes<User>> missing(ByteRange bytes,
                                                                  MemoryId memory) const
            {
                std::vector<MissingBytes<User>> list;
                for (const Region& region : overlapping(regions_, bytes))
                {
                    const Copy* const source = cheapest_source(region, memory);
                    if (source == nullptr)
                    {
                        continue;
                    }
                    const ByteRange part{std::max(region.bytes.begin, bytes.begin),
                                         std::min(region.bytes.end, bytes.end)};
                    if (list.empty() || list.back().source != source->memory ||
                        list.back().bytes.end != part.begin)
                    {
                        list.push_back({part, source->memory, {}});
                    }
                    list.back().bytes.end = part.end;
                    if (source->arrival)
                    {
                        list.back().behind.push_back(*source->arrival);
                    }
                }
                return list;
            }

            /**
             * @brief Makes room for one more user of @p bytes, so that entering it cannot fail.
             *
             * @param replaced Gets those who have ended, and room for those the new user replaces.
             */
            void make_room(ByteRange bytes, std::vector<User>& replaced)
            {
                cut(bytes.begin);
                cut(bytes.end);
                std::size_t users = 0;
                for (Region& region : overlapping(regions_, bytes))
                {
                    if (region.readers.size() == region.readers.capacity())
                    {
                        if (region.readers.size() >= K_UNASKED_READERS)
                        {
                            forget_ended(region.readers, replaced);
                        }
                        grow_when_half_full(region.readers);
                    }
                    grow_when_full(region.copies);
                    users += region.copies.size() + region.readers.size() + 1;
                }
                replaced.reserve(replaced.size() + users);
            }

            /// @brief Calls @p visit with each user that must be done before @p access.
            template <std::invocable<const User&> Visit>
            void visit_earlier(const RegionAccess& access, const Visit& visit) const
            {
                for (const Region& region : overlapping(regions_, access.bytes))
                {
                    for (const Copy& copy : region.copies)
                    {
                        if (copy.arrival && (access.writes || copy.memory == access.memory))
                        {
                            visit(*copy.arrival);
                        }
                    }
                    if (access.writes)
                    {
                        std::ranges::for_each(region.readers, visit);
                    }
                }
            }

            /// @brief Calls @p visit with everyone who may still use a byte.
            template <std::invocable<const User&> Visit>
            void visit_all(const Visit& visit) const
            {
                for (const Region& region : regions_)
                {
                    visit_earlier({region.bytes, K_HOST_MEMORY, true}, visit);
                }
            }

            /**
             * @brief Notes that @p user has the access @p access.
             *
             * @param replaced Gets the users nobody has to know any more.
             * @pre `make_room` was called for these bytes and @p replaced since the last entry.
             */
            void enter(const RegionAccess& access, const User& user,
                       std::vector<User>& replaced) noexcept
            {
                const std::span<Region> regions = overlapping(regions_, access.bytes);
                if (!access.writes)
                {
                    for (Region& region : regions)
                    {
                        enter_reader(region, user, replaced);
                    }
                    return;
                }
                if (regions.empty())
                {
                    return;
                }
                for (Region& region : regions)
                {
                    move_users(region, replaced);
                }
                regions.front().bytes.end = regions.back().bytes.end;
                regions.front().copies.push_back({access.memory, user});
                const auto first = regions_.begin() + (regions.data() - regions_.data());
                regions_.erase(first + 1, first + static_cast<std::ptrdiff_t>(regions.size()));
            }

            /// @brief Notes that @p memory gets a copy of @p bytes from @p arrival, or has it now.
            /// @pre The same as for `enter`.
            void enter_copy(ByteRange bytes, MemoryId memory,
                            const std::optional<User>& arrival) noexcept
            {
                for (Region& region : overlapping(regions_, bytes))
                {
                    region.copies.push_back({memory, arrival});
                }
            }

            /// @brief Returns how many regions there are.
            [[nodiscard]] std::size_t count() const noexcept
            {
                return regions_.size();
            }

        private:
            /// @brief Is how many readers a region has before it asks which of them have ended;
            /// asking may put a marker into a queue.
            static constexpr std::size_t K_UNASKED_READERS = 8;

            /// @brief Names a memory whose copy is current.
            struct Copy
            {
                    MemoryId memory;             /**< Names the memory. */
                    std::optional<User> arrival; /**< Brings the data there, unless it was there
                                                      from the start. */
            };

            /// @brief Holds bytes that are used alike.
            struct Region
            {
                    ByteRange bytes;           /**< Names the bytes. */
                    std::vector<Copy> copies;  /**< Lists the current copies. */
                    std::vector<User> readers; /**< Lists who reads one of them. */
            };

            /// @brief Returns the regions of @p regions that hold one of @p bytes.
            template <typename Regions>
            [[nodiscard]] static auto overlapping(Regions& regions, ByteRange bytes) noexcept
            {
                const auto first =
                    std::ranges::partition_point(regions,
                                                 [bytes](const Region& region)
                                                 {
                                                     return region.bytes.end <= bytes.begin;
                                                 });
                const auto last = std::partition_point(first, regions.end(),
                                                       [bytes](const Region& region)
                                                       {
                                                           return region.bytes.begin < bytes.end;
                                                       });
                return std::span(first, bytes.size() == 0 ? first : last);
            }

            /// @brief Returns the copy @p memory best gets the bytes from, or null when it has them
            /// or nobody does.
            [[nodiscard]] static const Copy* cheapest_source(const Region& region,
                                                             MemoryId memory) noexcept
            {
                const bool is_there = std::ranges::any_of(region.copies,
                                                          [memory](const Copy& copy)
                                                          {
                                                              return copy.memory == memory;
                                                          });
                if (is_there || region.copies.empty())
                {
                    return nullptr;
                }
                return &*std::ranges::min_element(region.copies, {}, &Copy::memory);
            }

            /// @brief Makes a region begin at @p place, unless that is an end of the buffer.
            void cut(std::size_t place)
            {
                const std::span<Region> holder = overlapping(regions_, {place, place + 1});
                if (holder.empty() || holder.front().bytes.begin == place)
                {
                    return;
                }
                Region behind = holder.front();
                behind.bytes.begin = place;
                const auto next = regions_.begin() + (holder.data() - regions_.data()) + 1;
                const auto added = regions_.insert(next, std::move(behind));
                (added - 1)->bytes.end = place;
            }

            /// @brief Moves the users in @p readers that have ended to @p replaced.
            static void forget_ended(std::vector<User>& readers, std::vector<User>& replaced)
            {
                const auto ended = std::ranges::stable_partition(readers,
                                                                 [](const User& reader)
                                                                 {
                                                                     return !reader.has_ended();
                                                                 });
                replaced.insert(replaced.end(), std::make_move_iterator(ended.begin()),
                                std::make_move_iterator(ended.end()));
                readers.erase(ended.begin(), ended.end());
            }

            /// @brief Gives @p list room for one more element, and for more when it is half full.
            template <typename Element>
            static void grow_when_half_full(std::vector<Element>& list)
            {
                if (list.size() >= list.capacity() / 2)
                {
                    list.reserve(2 * list.size() + 2);
                }
            }

            /// @brief Gives @p list room for one more element.
            template <typename Element>
            static void grow_when_full(std::vector<Element>& list)
            {
                if (list.size() == list.capacity())
                {
                    list.reserve(2 * list.size() + 2);
                }
            }

            /// @brief Adds @p user to the readers of @p region, in the place of one it replaces.
            static void enter_reader(Region& region, const User& user,
                                     std::vector<User>& replaced) noexcept
            {
                const auto earlier = std::ranges::find_if(region.readers,
                                                          [&user](const User& reader)
                                                          {
                                                              return user.replaces(reader);
                                                          });
                if (earlier == region.readers.end())
                {
                    region.readers.push_back(user);
                    return;
                }
                replaced.push_back(std::exchange(*earlier, user));
            }

            /// @brief Moves everyone who uses @p region to @p replaced and forgets its copies.
            static void move_users(Region& region, std::vector<User>& replaced) noexcept
            {
                for (Copy& copy : region.copies)
                {
                    if (copy.arrival)
                    {
                        replaced.push_back(std::move(*copy.arrival));
                    }
                }
                std::ranges::move(region.readers, std::back_inserter(replaced));
                region.copies.clear();
                region.readers.clear();
            }

            // They cover the buffer from its start to its end without a gap.
            std::vector<Region> regions_;
    };
} // namespace SushiSYCL::Api

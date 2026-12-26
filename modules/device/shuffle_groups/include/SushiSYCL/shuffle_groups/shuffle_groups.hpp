/**************************************************************************/
/* shuffle_groups.hpp                                                     */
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
 * @file shuffle_groups.hpp
 * @brief Declares the group algorithms of a target whose sub-groups exchange 32-bit words.
 * @author Mustafa Garip
 * @see modules/device/shuffle_groups/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

namespace SushiSYCL
{
    /**
     * @brief Combines values with shuffles in a sub-group and through local memory in a work-group.
     *
     * Every work-item of the scope makes the same calls in the same order.
     *
     * @tparam Target The target itself, with what `modules/device/shuffle_groups/README.md` lists.
     */
    template <typename Target>
    struct ShuffleGroups
    {
            /// @brief Returns the value the work-item @p source of @p scope gives.
            /// @pre @p source is one of them.
            template <typename Value>
            [[nodiscard, gnu::always_inline]] static Value
            select(GroupScope scope, const Value& value, std::uint64_t source)
            {
                if (scope == GroupScope::SubGroup || Target::sub_group_count() == 1)
                {
                    return from_lane(value, static_cast<std::uint32_t>(source));
                }
                auto* const slot = slots_for<Value, 1>();
                if (Target::local_linear_id() == source)
                {
                    store(*slot, value);
                }
                wait();
                Value selected = value;
                store(selected, *slot);
                wait();
                return selected;
            }

            /// @brief Returns the values of @p scope combined in the order of the work-items.
            template <typename Value, typename Combine>
            [[nodiscard, gnu::always_inline]] static Value
            reduce(GroupScope scope, const Value& value, Combine combine)
            {
                return combine_parts(scope, reduce_lanes(value, combine), combine);
            }

            /// @brief Returns whether @p value is true for a work-item of @p scope.
            [[nodiscard, gnu::always_inline]] static bool any(GroupScope scope, bool value)
            {
                return combine_parts(scope, Target::any_lane(value),
                                     [](bool left, bool right)
                                     {
                                         return left || right;
                                     });
            }

            /// @brief Returns the values up to that of the calling work-item, combined in order.
            template <typename Value, typename Combine>
            [[nodiscard, gnu::always_inline]] static Value
            inclusive_scan(GroupScope scope, const Value& value, Combine combine)
            {
                Value part = scan_lanes(value, combine);
                if (scope == GroupScope::SubGroup || Target::sub_group_count() == 1)
                {
                    return part;
                }
                const Value before = combine_earlier(part, combine);
                if (Target::sub_group_id() != 0)
                {
                    store(part, combine(before, part));
                }
                return part;
            }

            /// @brief Returns @p first combined with the values before that of the calling work-item.
            template <typename Value, typename Combine>
            [[nodiscard, gnu::always_inline]] static Value
            exclusive_scan(GroupScope scope, const Value& value, const Value& first,
                           Combine combine)
            {
                const std::uint32_t lane = Target::sub_group_local_id();
                const Value part = scan_lanes(value, combine);
                const Value previous = from_lane(part, lane == 0 ? 0 : lane - 1);
                Value total = first;
                if (scope == GroupScope::WorkGroup && Target::sub_group_count() != 1)
                {
                    const Value before = combine_earlier(part, combine);
                    if (Target::sub_group_id() != 0)
                    {
                        store(total, combine(total, before));
                    }
                }
                if (lane != 0)
                {
                    store(total, combine(total, previous));
                }
                return total;
            }

        private:
            /// @brief Counts the words a @p Value fills; the last one may be filled in part.
            template <typename Value>
            static constexpr std::size_t K_WORDS =
                (sizeof(Value) + sizeof(std::uint32_t) - 1) / sizeof(std::uint32_t);

            /// @brief Copies the bytes of @p value to @p place.
            template <typename Value>
            [[gnu::always_inline]] static void store(Value& place, const Value& value) noexcept
            {
                __builtin_memcpy(static_cast<void*>(&place), &value, sizeof(Value));
            }

            /// @brief Waits for the work-group and shows it what was written.
            [[gnu::always_inline]] static void wait()
            {
                Target::barrier(GroupScope::WorkGroup, MemoryScope::WorkGroup);
            }

            /// @brief Returns room for @p Count values, which the work-group shares.
            template <typename Value, std::size_t Count>
            [[nodiscard, gnu::always_inline]] static Value* slots_for()
            {
                static_assert(std::is_trivially_destructible_v<Value>,
                              "A value a group exchanges is copied as bytes.");
                return static_cast<Value*>(
                    Target::template static_local<Count * sizeof(Value), alignof(Value)>());
            }

            /// @brief Returns the value the lane @p lane of the sub-group gives.
            /// @pre @p lane is one of them.
            template <typename Value>
            [[nodiscard, gnu::always_inline]] static Value from_lane(const Value& value,
                                                                     std::uint32_t lane)
            {
                std::uint32_t words[K_WORDS<Value>] = {};
                __builtin_memcpy(words, &value, sizeof(Value));
                for (std::uint32_t& word : words)
                {
                    word = Target::shuffle(word, lane);
                }
                Value given = value;
                __builtin_memcpy(static_cast<void*>(&given), words, sizeof(Value));
                return given;
            }

            /// @brief Returns the values of the sub-group combined in the order of its lanes.
            template <typename Value, typename Combine>
            [[nodiscard, gnu::always_inline]] static Value reduce_lanes(const Value& value,
                                                                        Combine combine)
            {
                const std::uint32_t lane = Target::sub_group_local_id();
                const std::uint32_t size = Target::sub_group_size();
                // Before each step a lane holds the values of itself and of `step - 1` after it.
                Value total = value;
                for (std::uint32_t step = 1; step < size; step *= 2)
                {
                    const bool has_next = lane + step < size;
                    const Value next = from_lane(total, has_next ? lane + step : lane);
                    if (has_next)
                    {
                        store(total, combine(total, next));
                    }
                }
                return from_lane(total, 0);
            }

            /// @brief Returns the values of the lanes up to the calling one, combined in order.
            template <typename Value, typename Combine>
            [[nodiscard, gnu::always_inline]] static Value scan_lanes(const Value& value,
                                                                      Combine combine)
            {
                const std::uint32_t lane = Target::sub_group_local_id();
                const std::uint32_t size = Target::sub_group_size();
                // Before each step a lane holds the values of itself and of `step - 1` before it.
                Value total = value;
                for (std::uint32_t step = 1; step < size; step *= 2)
                {
                    const bool has_previous = lane >= step;
                    const Value previous = from_lane(total, has_previous ? lane - step : lane);
                    if (has_previous)
                    {
                        store(total, combine(previous, total));
                    }
                }
                return total;
            }

            /// @brief Returns the parts of the sub-groups of @p scope combined in their order.
            /// @pre The lanes of a sub-group give the same @p part.
            template <typename Value, typename Combine>
            [[nodiscard, gnu::always_inline]] static Value
            combine_parts(GroupScope scope, const Value& part, Combine combine)
            {
                const std::uint32_t count = Target::sub_group_count();
                if (scope == GroupScope::SubGroup || count == 1)
                {
                    return part;
                }
                auto* const slots = slots_for<Value, Target::K_MAX_SUB_GROUPS>();
                publish(slots, part, 0);
                wait();
                const Value total = combine_slots(slots, count, part, combine);
                wait();
                return total;
            }

            /// @brief Writes @p part of the lane @p lane to the slot of its sub-group.
            template <typename Value>
            [[gnu::always_inline]] static void publish(Value* slots, const Value& part,
                                                       std::uint32_t lane)
            {
                if (Target::sub_group_local_id() == lane)
                {
                    store(slots[Target::sub_group_id()], part);
                }
            }

            /// @brief Returns the first @p count slots combined in order.
            /// @param otherwise Is returned for a count of 0.
            template <typename Value, typename Combine>
            [[nodiscard, gnu::always_inline]] static Value
            combine_slots(const Value* slots, std::uint32_t count, const Value& otherwise,
                          Combine combine)
            {
                Value total = otherwise;
                if (count != 0 && Target::sub_group_local_id() == 0)
                {
                    store(total, slots[0]);
                    for (std::uint32_t slot = 1; slot < count; ++slot)
                    {
                        store(total, combine(total, slots[slot]));
                    }
                }
                return from_lane(total, 0);
            }

            /// @brief Returns the values of the sub-groups before the calling one, combined in order.
            /// @param part Is what `scan_lanes` returned; the last lane holds its sub-group's total.
            template <typename Value, typename Combine>
            [[nodiscard, gnu::always_inline]] static Value combine_earlier(const Value& part,
                                                                           Combine combine)
            {
                auto* const slots = slots_for<Value, Target::K_MAX_SUB_GROUPS>();
                publish(slots, part, Target::sub_group_size() - 1);
                wait();
                const Value before = combine_slots(slots, Target::sub_group_id(), part, combine);
                wait();
                return before;
            }
    };
} // namespace SushiSYCL

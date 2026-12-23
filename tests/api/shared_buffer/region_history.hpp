/**************************************************************************/
/* region_history.hpp                                                     */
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
 * @file region_history.hpp
 * @brief Runs random accesses of a region map in every order it allows.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <random>
#include <vector>

#include <SushiSYCL/shared_buffer/region_map.hpp>

/// @brief Names a step of a history, which comes after the earlier steps of its lane.
class HistoryStep final
{
    public:
        /// @brief Is the step @p number in @p lane; @p ended says which steps have ended.
        HistoryStep(std::shared_ptr<const std::vector<char>> ended, std::size_t number,
                    int lane) noexcept
            : ended_(std::move(ended)), number_(number), lane_(lane)
        {
        }

        /// @brief Returns whether whoever waits for this one waits for @p earlier too.
        bool replaces(const HistoryStep& earlier) const noexcept
        {
            return lane_ == earlier.lane_ && number_ >= earlier.number_;
        }

        /// @brief Returns whether it has run.
        bool has_ended() const noexcept
        {
            return (*ended_)[number_] != 0;
        }

        /// @brief Returns its number.
        std::size_t number() const noexcept
        {
            return number_;
        }

    private:
        std::shared_ptr<const std::vector<char>> ended_;
        std::size_t number_;
        int lane_;
};

/**
 * @brief Gives a region map random accesses and runs them in a random order that its answers allow.
 *
 * Each byte of each memory is a number: that of the step that wrote it last. A step reads what the
 * steps would have left there one after the other, or the map has missed a copy or a wait.
 */
class RegionHistory final
{
    public:
        /// @brief Begins the history of the number @p seed; the host has data from the start on in
        /// every second one.
        explicit RegionHistory(unsigned int seed) : random_(seed)
        {
            if (seed % 2 == 0)
            {
                map_.start_in(SushiSYCL::Api::K_HOST_MEMORY);
                expected_.fill(K_AT_START);
                memories_[SushiSYCL::Api::K_HOST_MEMORY].fill(K_AT_START);
            }
        }

        /// @brief Makes @p count accesses, runs them all and returns how many bytes were wrong.
        int run(int count)
        {
            for (int access = 0; access < count; ++access)
            {
                make_access();
                if (pick(3) == 0)
                {
                    run_a_ready_step();
                }
            }
            while (std::ranges::count(*ended_, 0) != static_cast<std::ptrdiff_t>(room_left()))
            {
                run_a_ready_step();
            }
            return mistakes_;
        }

    private:
        static constexpr std::size_t K_BYTES = 24;
        static constexpr std::size_t K_MOST_STEPS = 512;
        static constexpr std::size_t K_NOBODY = K_MOST_STEPS;
        static constexpr std::size_t K_AT_START = K_MOST_STEPS + 1;
        static constexpr int K_LANES = 3;

        using Bytes = std::array<std::size_t, K_BYTES>;

        /// @brief Is an access or a copy that waits for others.
        struct Step
        {
                SushiSYCL::Api::RegionAccess access; /**< Is the access, or where a copy goes. */
                SushiSYCL::Api::MemoryId source;     /**< Is where a copy comes from. */
                bool is_copy;                        /**< Says whether it is a copy. */
                bool reads;                          /**< Says whether an access reads. */
                int lane;                            /**< Names the lane. */
                Bytes expected;                      /**< Is what the access must read. */
                std::vector<std::size_t> behind;     /**< Numbers the steps before it. */
        };

        /// @brief Returns a random number below @p end.
        std::size_t pick(std::size_t end)
        {
            return std::uniform_int_distribution<std::size_t>(0, end - 1)(random_);
        }

        /// @brief Counts the steps there is still room for.
        std::size_t room_left() const noexcept
        {
            return K_MOST_STEPS - steps_.size();
        }

        /// @brief Adds the step @p step and returns its name.
        HistoryStep add(Step step)
        {
            const HistoryStep name(ended_, steps_.size(), step.lane);
            steps_.push_back(std::move(step));
            return name;
        }

        /// @brief Makes one access, and before it the copies it needs.
        void make_access()
        {
            const std::size_t begin = pick(K_BYTES);
            const std::size_t end = begin + 1 + pick(K_BYTES - begin);
            constexpr std::array<SushiSYCL::Api::MemoryId, 3> K_MEMORIES{0, 2, 3};
            const SushiSYCL::Api::RegionAccess access{
                {begin, end}, K_MEMORIES[pick(K_MEMORIES.size())], pick(2) == 0};
            const bool reads = !access.writes || pick(2) == 0;
            const int lane = static_cast<int>(pick(K_LANES));
            std::vector<HistoryStep> replaced;
            if (reads)
            {
                bring(access, lane, replaced);
            }
            map_.make_room(access.bytes, replaced);
            Step step{access, 0, false, reads, lane, expected_, {}};
            map_.visit_earlier(access,
                               [&step](const HistoryStep& earlier)
                               {
                                   step.behind.push_back(earlier.number());
                               });
            const HistoryStep name = add(std::move(step));
            map_.enter(access, name, replaced);
            if (access.writes)
            {
                std::fill(expected_.begin() + begin, expected_.begin() + end, name.number());
            }
        }

        /// @brief Copies what the memory of @p access lacks there.
        void bring(const SushiSYCL::Api::RegionAccess& access, int lane,
                   std::vector<HistoryStep>& replaced)
        {
            for (const auto& missing : map_.missing(access.bytes, access.memory))
            {
                map_.make_room(missing.bytes, replaced);
                Step copy{{missing.bytes, access.memory, true},
                          missing.source,
                          true,
                          false,
                          lane,
                          {},
                          {}};
                std::ranges::transform(missing.behind, std::back_inserter(copy.behind),
                                       &HistoryStep::number);
                map_.enter_copy(missing.bytes, access.memory, add(std::move(copy)));
            }
        }

        /// @brief Returns whether the step @p number has yet to run and waits for nobody.
        bool is_ready(std::size_t number) const
        {
            const auto has_run = [this](std::size_t earlier)
            {
                return (*ended_)[earlier] != 0;
            };
            bool is_next_in_lane = true;
            for (std::size_t earlier = 0; earlier < number; ++earlier)
            {
                is_next_in_lane = is_next_in_lane &&
                                  (steps_[earlier].lane != steps_[number].lane || has_run(earlier));
            }
            return !has_run(number) && is_next_in_lane &&
                   std::ranges::all_of(steps_[number].behind, has_run);
        }

        /// @brief Runs a random one of the steps that wait for nobody.
        void run_a_ready_step()
        {
            std::vector<std::size_t> ready;
            for (std::size_t number = 0; number < steps_.size(); ++number)
            {
                if (is_ready(number))
                {
                    ready.push_back(number);
                }
            }
            if (!ready.empty())
            {
                run_step(ready[pick(ready.size())]);
            }
        }

        /// @brief Runs the step @p number and counts what it reads wrong.
        void run_step(std::size_t number)
        {
            const Step& step = steps_[number];
            Bytes& memory = memories_[step.access.memory];
            for (std::size_t byte = step.access.bytes.begin; byte < step.access.bytes.end; ++byte)
            {
                if (step.is_copy)
                {
                    memory[byte] = memories_[step.source][byte];
                    continue;
                }
                const bool is_known = step.expected[byte] != K_NOBODY;
                mistakes_ += step.reads && is_known && memory[byte] != step.expected[byte] ? 1 : 0;
                memory[byte] = step.access.writes ? number : memory[byte];
            }
            (*ended_)[number] = 1;
        }

        /// @brief Returns bytes nobody has written.
        static Bytes unwritten()
        {
            Bytes bytes;
            bytes.fill(K_NOBODY);
            return bytes;
        }

        std::mt19937 random_;
        SushiSYCL::Api::RegionMap<HistoryStep> map_{K_BYTES};
        std::shared_ptr<std::vector<char>> ended_ =
            std::make_shared<std::vector<char>>(K_MOST_STEPS, char{0});
        std::vector<Step> steps_;
        Bytes expected_ = unwritten();
        std::array<Bytes, 4> memories_{unwritten(), unwritten(), unwritten(), unwritten()};
        int mistakes_ = 0;
};

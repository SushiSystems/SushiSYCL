/**************************************************************************/
/* queue_lane.hpp                                                         */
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
 * @file queue_lane.hpp
 * @brief Declares one in-order part of a SYCL queue, with the marks made for its events.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Api
{
    /// @brief Marks a command only when somebody asks for its end; its queue's lock guards it.
    class QueueLane final
    {
        public:
            /// @brief Counts the marks a lane keeps.
            static constexpr std::size_t K_MARKS = 16;

            /// @brief Takes over @p queue.
            explicit QueueLane(std::unique_ptr<Runtime::InOrderQueue> queue) noexcept;

            /// @brief Returns the queue the commands of the lane go through.
            [[nodiscard]] Runtime::InOrderQueue& queue() noexcept;

            /**
             * @brief Returns a mark at or behind the command numbered @p sequence, with no point
             *        of the host between the two.
             *
             * @return Nothing when the command has ended without a failure. A lane that cannot make
             *         a mark waits for its commands and returns nothing, or, when they wait for the
             *         host, returns the failure.
             */
            [[nodiscard]] Result<std::optional<Runtime::Mark>> mark_behind(std::uint64_t sequence);

            /// @brief Holds the commands that follow until the point of @p mark is reached.
            /// @return The failure to mark the commands before it.
            Status put_behind(const Runtime::Mark& mark);

            /**
             * @brief Holds the commands that follow until the end of the barrier numbered @p barrier.
             *
             * @param end Is its mark, or nothing when it has ended.
             * @return As `put_behind` does.
             */
            Status put_behind_barrier(std::uint64_t barrier,
                                      const std::optional<Runtime::Mark>& end);

            /// @brief Notes that the last command is the barrier numbered @p barrier, so that what
            /// the lane waits for is what the barrier does.
            void note_barrier(std::uint64_t barrier) noexcept;

            /// @brief Returns the number of the last barrier the lane is behind, or 0.
            [[nodiscard]] std::uint64_t barrier() const noexcept;

            /// @brief Returns whether a command put here now waits for nothing the host has yet to
            /// do, or for barriers alone.
            [[nodiscard]] bool is_open() const noexcept;

        private:
            /// @brief Returns the kept mark nearest behind the command @p sequence, or null; one
            /// with a failure the queue has handed over does not count.
            [[nodiscard]] const Runtime::Mark* nearest_mark(std::uint64_t sequence) const noexcept;

            /// @brief Keeps a mark behind the commands so far until they have ended.
            Status seal();

            std::unique_ptr<Runtime::InOrderQueue> queue_;
            std::array<std::optional<Runtime::Mark>, K_MARKS> marks_;
            std::size_t next_mark_ = 0;
            // The commands behind each of them wait for the host.
            std::vector<Runtime::Mark> seals_;
            std::uint64_t barrier_ = 0;
            bool waits_for_barriers_alone_ = false;
    };
} // namespace SushiSYCL::Api

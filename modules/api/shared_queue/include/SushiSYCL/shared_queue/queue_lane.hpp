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
             * @brief Returns a mark at or behind the command numbered @p sequence.
             *
             * @return Nothing when the command has ended without a failure. A lane that cannot make
             *         a mark waits for its commands first, and returns nothing then either.
             */
            [[nodiscard]] std::optional<Runtime::Mark> mark_behind(std::uint64_t sequence);

            /**
             * @brief Returns the failure the lane has shown by now and lets it take commands again.
             *
             * After a failure it waits for the commands that follow, which the lane skipped.
             */
            [[nodiscard]] Status take_failure();

        private:
            std::unique_ptr<Runtime::InOrderQueue> queue_;
            std::array<std::optional<Runtime::Mark>, K_MARKS> marks_;
            std::size_t next_mark_ = 0;
    };
} // namespace SushiSYCL::Api

/**************************************************************************/
/* failure_cell.hpp                                                       */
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
 * @file failure_cell.hpp
 * @brief Declares the place where a queue keeps the first failure of a run.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <atomic>
#include <cstdint>

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Keeps the first failure between two drains of a queue, and the command it belongs to.
     *
     * It is written once and never cleared. Any thread may call it.
     */
    class FailureCell final
    {
        public:
            /**
             * @brief Keeps @p failure unless there is an earlier one.
             *
             * @param sequence The first command it touched; 0 when nobody can tell which.
             */
            void fail(Status failure, std::uint64_t sequence) noexcept
            {
                if (!is_taken_.exchange(true, std::memory_order_relaxed))
                {
                    sequence_ = sequence;
                    status_.store(failure, std::memory_order_release);
                }
            }

            /// @brief Returns the failure, or `Status::Ok` without one.
            Status status() const noexcept
            {
                return status_.load(std::memory_order_acquire);
            }

            /// @brief Returns the failure when it touched a command up to @p sequence.
            Status status_up_to(std::uint64_t sequence) const noexcept
            {
                const Status failure = status();
                return failure != Status::Ok && sequence_ <= sequence ? failure : Status::Ok;
            }

            /// @brief Says that the queue has drained and writes no failure here any more.
            void end() noexcept
            {
                has_ended_.store(true, std::memory_order_release);
            }

            /// @brief Returns whether the queue has drained since.
            [[nodiscard]] bool has_ended() const noexcept
            {
                return has_ended_.load(std::memory_order_acquire);
            }

        private:
            std::atomic<bool> is_taken_{false};
            std::atomic<bool> has_ended_{false};
            std::atomic<Status> status_{Status::Ok};
            // The writer sets it before the status, so whoever sees a failure sees its command.
            std::uint64_t sequence_ = 0;
    };
} // namespace SushiSYCL::Runtime

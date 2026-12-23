/**************************************************************************/
/* queue_progress.hpp                                                     */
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
 * @file queue_progress.hpp
 * @brief Holds how far a queue has come.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <atomic>
#include <cstdint>

namespace SushiSYCL::Runtime
{
    /// @brief Keeps the number of a queue's last command known to have ended; any thread may call
    /// it.
    class QueueProgress final
    {
        public:
            /// @brief Returns the number of that command, or 0 before the first one has ended.
            [[nodiscard]] std::uint64_t completed() const noexcept
            {
                return completed_.load(std::memory_order_acquire);
            }

            /// @brief Notes that the commands up to @p sequence have ended.
            void complete_up_to(std::uint64_t sequence) noexcept
            {
                std::uint64_t known = completed_.load(std::memory_order_relaxed);
                while (known < sequence &&
                       !completed_.compare_exchange_weak(known, sequence, std::memory_order_release,
                                                         std::memory_order_relaxed))
                {
                }
            }

        private:
            std::atomic<std::uint64_t> completed_{0};
    };
} // namespace SushiSYCL::Runtime

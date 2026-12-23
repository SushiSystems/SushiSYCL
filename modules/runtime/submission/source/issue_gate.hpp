/**************************************************************************/
/* issue_gate.hpp                                                         */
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
 * @file issue_gate.hpp
 * @brief Declares the gate that is open once a point has been issued.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <atomic>
#include <memory>
#include <mutex>

#include "issue_waiters.hpp"

namespace SushiSYCL::Runtime
{
    class IssueWaiter;

    /// @brief Holds back whoever waits for a point that has not been issued; any thread may call it.
    class IssueGate final
    {
        public:
            /// @brief Closes the gate.
            /// @pre No other thread knows it yet.
            void close() noexcept;

            /// @brief Opens the gate for good and lets the waiters go on, in the order they came.
            /// @pre The caller keeps the gate alive until the call returns.
            void open() noexcept;

            /// @brief Opens the gate for good and adds the waiters to @p woken.
            /// @pre The caller keeps the gate alive until the call returns.
            void open(IssueWaiters& woken) noexcept;

            /// @brief Returns whether the gate is open.
            [[nodiscard]] bool is_open() const noexcept;

            /// @brief Blocks the calling thread until the gate is open.
            void wait() const noexcept;

            /// @brief Lets @p waiter go on when the gate opens.
            /// @return False when it is open already; the waiter is not called then.
            [[nodiscard]] bool wake_when_open(std::shared_ptr<IssueWaiter> waiter) noexcept;

        private:
            std::atomic<bool> is_open_{true};
            std::mutex mutex_;
            IssueWaiters waiters_;
    };
} // namespace SushiSYCL::Runtime

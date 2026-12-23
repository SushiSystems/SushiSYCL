/**************************************************************************/
/* issue_waiters.hpp                                                      */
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
 * @file issue_waiters.hpp
 * @brief Declares `IssueWaiters`, those who go on one after the other.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <memory>

namespace SushiSYCL::Runtime
{
    class IssueWaiter;

    /// @brief Lists those who wait for points, in the order they came; one thread at a time uses it.
    class IssueWaiters final
    {
        public:
            /// @brief Adds @p waiter, which is in no other list.
            void add(std::shared_ptr<IssueWaiter> waiter) noexcept;

            /// @brief Moves the waiters of @p others behind those of this list.
            void append(IssueWaiters& others) noexcept;

            /**
             * @brief Lets each waiter go on; the caller holds no lock they take.
             *
             * A waiter that wakes others in turn leaves them to the call it runs in, so that a long
             * chain of points needs no deep stack.
             */
            void resume_all() noexcept;

        private:
            /// @brief Returns the oldest waiter, which leaves the list, or null.
            std::shared_ptr<IssueWaiter> take_first() noexcept;

            std::shared_ptr<IssueWaiter> first_;
            IssueWaiter* last_ = nullptr;
    };
} // namespace SushiSYCL::Runtime

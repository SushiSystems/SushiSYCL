/**************************************************************************/
/* issue_waiter.hpp                                                       */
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
 * @file issue_waiter.hpp
 * @brief Declares who is told that a point has been issued.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <memory>

namespace SushiSYCL::Runtime
{
    /// @brief Goes on once a point has been issued; it waits for one point at a time.
    class IssueWaiter
    {
        public:
            IssueWaiter() = default;
            IssueWaiter(const IssueWaiter&) = delete;
            IssueWaiter& operator=(const IssueWaiter&) = delete;
            IssueWaiter(IssueWaiter&&) = delete;
            IssueWaiter& operator=(IssueWaiter&&) = delete;
            virtual ~IssueWaiter() = default;

            /// @brief Goes on; the thread that issued the point calls it and holds no lock.
            virtual void resume() noexcept = 0;

        private:
            friend class IssueWaiters;

            std::shared_ptr<IssueWaiter> next_;
    };
} // namespace SushiSYCL::Runtime

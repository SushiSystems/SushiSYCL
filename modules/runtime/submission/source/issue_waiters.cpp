/**************************************************************************/
/* issue_waiters.cpp                                                      */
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
 * @file issue_waiters.cpp
 * @brief Implements `IssueWaiters`.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include "issue_waiters.hpp"

#include <utility>

#include <SushiSYCL/submission/issue_waiter.hpp>

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Points to the list the thread works through, or is null.
        thread_local IssueWaiters* running = nullptr;
    } // namespace

    void IssueWaiters::add(std::shared_ptr<IssueWaiter> waiter) noexcept
    {
        IssueWaiter* const added = waiter.get();
        (first_ == nullptr ? first_ : last_->next_) = std::move(waiter);
        last_ = added;
    }

    void IssueWaiters::append(IssueWaiters& others) noexcept
    {
        while (std::shared_ptr<IssueWaiter> waiter = others.take_first())
        {
            add(std::move(waiter));
        }
    }

    void IssueWaiters::resume_all() noexcept
    {
        if (running != nullptr)
        {
            running->append(*this);
            return;
        }
        running = this;
        while (const std::shared_ptr<IssueWaiter> waiter = take_first())
        {
            waiter->resume();
        }
        running = nullptr;
    }

    std::shared_ptr<IssueWaiter> IssueWaiters::take_first() noexcept
    {
        std::shared_ptr<IssueWaiter> waiter = std::move(first_);
        if (waiter != nullptr)
        {
            // It may wait for another point as soon as it goes on, so its link is free by then.
            first_ = std::move(waiter->next_);
        }
        return waiter;
    }
} // namespace SushiSYCL::Runtime

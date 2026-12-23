/**************************************************************************/
/* issue_gate.cpp                                                         */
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
 * @file issue_gate.cpp
 * @brief Implements the gate that is open once a point has been issued.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include "issue_gate.hpp"

#include <utility>

#include <SushiSYCL/submission/issue_waiter.hpp>

namespace SushiSYCL::Runtime
{
    void IssueGate::close() noexcept
    {
        is_open_.store(false, std::memory_order_relaxed);
    }

    void IssueGate::open() noexcept
    {
        IssueWaiters woken;
        open(woken);
        woken.resume_all();
    }

    void IssueGate::open(IssueWaiters& woken) noexcept
    {
        {
            const std::scoped_lock lock(mutex_);
            is_open_.store(true, std::memory_order_release);
            woken.append(waiters_);
        }
        is_open_.notify_all();
    }

    bool IssueGate::is_open() const noexcept
    {
        return is_open_.load(std::memory_order_acquire);
    }

    void IssueGate::wait() const noexcept
    {
        is_open_.wait(false, std::memory_order_acquire);
    }

    bool IssueGate::wake_when_open(std::shared_ptr<IssueWaiter> waiter) noexcept
    {
        const std::scoped_lock lock(mutex_);
        if (is_open())
        {
            return false;
        }
        waiters_.add(std::move(waiter));
        return true;
    }
} // namespace SushiSYCL::Runtime

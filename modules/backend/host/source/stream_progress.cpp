/**************************************************************************/
/* stream_progress.cpp                                                    */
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
 * @file stream_progress.cpp
 * @brief Defines the count of ended commands and its waiters.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "stream_progress.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

namespace SushiSYCL::HostBackend
{
    bool StreamProgress::has_reached(std::uint64_t count) const noexcept
    {
        return reached_.load(std::memory_order_acquire) >= count;
    }

    void StreamProgress::wait_until(std::uint64_t count)
    {
        if (has_reached(count))
        {
            return;
        }
        std::unique_lock lock(mutex_);
        moved_.wait(lock,
                    [this, count]
                    {
                        return has_reached(count);
                    });
    }

    bool StreamProgress::call_when_reached(std::uint64_t count, std::function<void()> resume)
    {
        const std::scoped_lock lock(mutex_);
        if (has_reached(count))
        {
            return false;
        }
        waiters_.push_back({count, std::move(resume)});
        return true;
    }

    void StreamProgress::reach(std::uint64_t count)
    {
        std::vector<Waiter> due;
        {
            const std::scoped_lock lock(mutex_);
            reached_.store(count, std::memory_order_release);
            const auto first_due = std::partition(waiters_.begin(), waiters_.end(),
                                                  [count](const Waiter& waiter)
                                                  {
                                                      return waiter.count > count;
                                                  });
            due.assign(std::make_move_iterator(first_due), std::make_move_iterator(waiters_.end()));
            waiters_.erase(first_due, waiters_.end());
        }
        moved_.notify_all();
        for (const Waiter& waiter : due)
        {
            waiter.resume();
        }
    }
} // namespace SushiSYCL::HostBackend

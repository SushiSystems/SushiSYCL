/**************************************************************************/
/* host_task.cpp                                                          */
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
 * @file host_task.cpp
 * @brief Implements one host task on its way to a thread.
 * @author Mustafa Garip
 * @see modules/runtime/host_tasks/README.md
 */

#include "host_task.hpp"

#include <utility>

#include <SushiSYCL/submission/owed_point.hpp>

namespace SushiSYCL::Runtime
{
    HostTask::HostTask(HostThreads& threads, HostWork work, std::vector<Mark> behind,
                       HostPoint end) noexcept
        : threads_(threads),
          work_(std::move(work)),
          behind_(std::move(behind)),
          end_(std::move(end))
    {
    }

    void HostTask::resume() noexcept
    {
        for (; issued_ < behind_.size(); ++issued_)
        {
            if (behind_[issued_].wake_when_issued(shared_from_this()))
            {
                return;
            }
        }
        threads_.post(shared_from_this());
    }

    void HostTask::run() noexcept
    {
        Status failure = wait_for_marks();
        {
            const OwedPoint owed(end_.mark());
            if (failure == Status::Ok)
            {
                failure = work_();
            }
            // What the work holds may matter to whoever waits for its end.
            work_ = nullptr;
        }
        behind_.clear();
        end_.reach(failure);
    }

    Status HostTask::wait_for_marks() const noexcept
    {
        Status first = Status::Ok;
        for (const Mark& mark : behind_)
        {
            const Status waited = mark.wait();
            first = first == Status::Ok ? waited : first;
        }
        return first;
    }
} // namespace SushiSYCL::Runtime

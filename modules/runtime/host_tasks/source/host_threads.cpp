/**************************************************************************/
/* host_threads.cpp                                                       */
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
 * @file host_threads.cpp
 * @brief Implements the threads that run host tasks.
 * @author Mustafa Garip
 * @see modules/runtime/host_tasks/README.md
 */

#include <SushiSYCL/host_tasks/host_threads.hpp>

#include <algorithm>
#include <exception>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "host_tasks_log_category.hpp"

namespace SushiSYCL::Runtime
{
    HostThreads::HostThreads(std::uint32_t most) noexcept : most_(most)
    {
    }

    HostThreads::~HostThreads()
    {
        {
            const std::scoped_lock lock(mutex_);
            is_stopping_ = true;
        }
        work_ready_.notify_all();
        std::ranges::for_each(threads_, &std::thread::join);
    }

    Status HostThreads::prepare() noexcept
    {
        const std::scoped_lock lock(mutex_);
        return !threads_.empty() || start_thread() ? Status::Ok : Status::OutOfHostMemory;
    }

    void HostThreads::post(std::shared_ptr<HostThreadTask> task) noexcept
    {
        {
            const std::scoped_lock lock(mutex_);
            HostThreadTask* const added = task.get();
            (first_ == nullptr ? first_ : last_->next_) = std::move(task);
            last_ = added;
            ++waiting_;
            if (waiting_ > idle_ && threads_.size() < most_)
            {
                static_cast<void>(start_thread());
            }
        }
        work_ready_.notify_one();
    }

    bool HostThreads::start_thread() noexcept
    {
        try
        {
            threads_.emplace_back(&HostThreads::work, this);
            return true;
        }
        catch (const std::exception& error)
        {
            SY_LOG_WARN(K_HOST_TASKS_LOG_CATEGORY,
                        "the system starts no more threads for host tasks: {}; {} are there",
                        error.what(), threads_.size());
            return false;
        }
    }

    void HostThreads::work() noexcept
    {
        std::unique_lock lock(mutex_);
        for (;;)
        {
            ++idle_;
            work_ready_.wait(lock,
                             [this]
                             {
                                 return first_ != nullptr || is_stopping_;
                             });
            --idle_;
            if (first_ == nullptr)
            {
                return;
            }
            std::shared_ptr<HostThreadTask> task = std::move(first_);
            first_ = std::move(task->next_);
            --waiting_;
            lock.unlock();
            task->run();
            task.reset();
            lock.lock();
        }
    }
} // namespace SushiSYCL::Runtime

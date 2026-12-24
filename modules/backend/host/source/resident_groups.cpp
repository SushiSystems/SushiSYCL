/**************************************************************************/
/* resident_groups.cpp                                                    */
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
 * @file resident_groups.cpp
 * @brief Runs the work-groups of a launch at once.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "resident_groups.hpp"

#include <latch>
#include <new>
#include <system_error>

#include <SushiSYCL/logging/log.hpp>

#include "host_commands.hpp"
#include "host_log_category.hpp"

namespace SushiSYCL::HostBackend
{
    ResidentGroups::ResidentGroups(std::uint32_t count) noexcept : count_(count)
    {
    }

    std::uint32_t ResidentGroups::most_groups() const noexcept
    {
        return count_;
    }

    Status ResidentGroups::start()
    {
        const std::scoped_lock lock(mutex_);
        if (workers_ != nullptr)
        {
            return Status::Ok;
        }
        try
        {
            workers_ = std::make_unique<HostWorkers>(count_);
            return Status::Ok;
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
        catch (const std::system_error& error)
        {
            SY_LOG_ERROR(K_HOST_LOG_CATEGORY,
                         "cannot start {} threads for work-groups that wait for each other: {}; "
                         "the launch is refused",
                         count_, error.what());
            return Status::BackendFailure;
        }
    }

    void ResidentGroups::run(const GroupCommand& command)
    {
        // One loop at a time, so each of its groups finds a thread that takes nothing else.
        const std::scoped_lock lock(mutex_);
        std::latch ended(1);
        workers_->pool().post(
            [this, &command, &ended](WorkerPool::Worker& thread)
            {
                HostWorker worker{thread, *workers_};
                run_command(command, worker);
                ended.count_down();
            });
        ended.wait();
    }
} // namespace SushiSYCL::HostBackend

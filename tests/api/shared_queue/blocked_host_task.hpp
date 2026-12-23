/**************************************************************************/
/* blocked_host_task.hpp                                                  */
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
 * @file blocked_host_task.hpp
 * @brief Runs a host task that ends when the test says so.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#pragma once

#include <future>

#include <SushiSYCL/host_tasks/host_tasks.hpp>
#include <SushiSYCL/status/status.hpp>

#include "recorded_shared_queue.hpp"

/// @brief Is a host task of a queue that waits for the test; it ends with this object at the latest.
class BlockedHostTask final
{
    public:
        /// @brief Gives the task to @p queue behind @p dependencies.
        BlockedHostTask(RecordedSharedQueue& queue, SushiSYCL::Runtime::HostTasks& tasks,
                        const SushiSYCL::Api::Dependencies& dependencies = {})
        {
            given_ = queue->run_on_host(
                tasks,
                [opened = gate_.get_future()]() mutable
                {
                    return opened.get();
                },
                dependencies, ticket_);
        }

        BlockedHostTask(const BlockedHostTask&) = delete;
        BlockedHostTask& operator=(const BlockedHostTask&) = delete;
        BlockedHostTask(BlockedHostTask&&) = delete;
        BlockedHostTask& operator=(BlockedHostTask&&) = delete;

        ~BlockedHostTask()
        {
            if (!has_ended_)
            {
                end();
            }
        }

        /// @brief Lets the task return @p status, once.
        void end(SushiSYCL::Status status = SushiSYCL::Status::Ok)
        {
            has_ended_ = true;
            gate_.set_value(status);
        }

        /// @brief Returns what the queue said when it got the task.
        SushiSYCL::Status given() const noexcept
        {
            return given_;
        }

        /// @brief Returns the name of the task.
        const SushiSYCL::Api::EventTicket& ticket() const noexcept
        {
            return ticket_;
        }

    private:
        std::promise<SushiSYCL::Status> gate_;
        SushiSYCL::Api::EventTicket ticket_;
        SushiSYCL::Status given_ = SushiSYCL::Status::Ok;
        bool has_ended_ = false;
};

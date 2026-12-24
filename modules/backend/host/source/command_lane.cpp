/**************************************************************************/
/* command_lane.cpp                                                       */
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
 * @file command_lane.cpp
 * @brief Defines the running of a host stream's commands in order.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "command_lane.hpp"

#include <chrono>
#include <cstring>
#include <utility>
#include <variant>

namespace SushiSYCL::HostBackend
{
    const void* CommandLane::Batch::keep(const void* object, std::size_t size,
                                         std::size_t alignment)
    {
        void* const copy = objects_.allocate(size, alignment);
        std::memcpy(copy, object, size);
        return copy;
    }

    void CommandLane::Batch::clear() noexcept
    {
        commands.clear();
        objects_.release();
    }

    CommandLane::CommandLane(HostWorkers& workers)
        : workers_(workers), progress_(std::make_shared<StreamProgress>())
    {
    }

    const std::shared_ptr<StreamProgress>& CommandLane::progress() const noexcept
    {
        return progress_;
    }

    std::uint64_t CommandLane::given() const
    {
        const std::scoped_lock lock(mutex_);
        return given_;
    }

    void CommandLane::add(HostCommand command)
    {
        const std::scoped_lock lock(mutex_);
        start();
        batches_[given_batch_].commands.push_back(std::move(command));
        ++given_;
    }

    void CommandLane::add_kernel(RangeCommand command, std::size_t size, std::size_t alignment)
    {
        add_with_object(command, size, alignment);
    }

    void CommandLane::add_kernel(GroupCommand command, std::size_t size, std::size_t alignment)
    {
        add_with_object(command, size, alignment);
    }

    void CommandLane::add_kernel(ResidentGroupCommand command, std::size_t size,
                                 std::size_t alignment)
    {
        add_with_object(command, size, alignment);
    }

    template <typename Command>
    void CommandLane::add_with_object(Command command, std::size_t size, std::size_t alignment)
    {
        const std::scoped_lock lock(mutex_);
        start();
        Batch& batch = batches_[given_batch_];
        command.argument = batch.keep(command.argument, size, alignment);
        batch.commands.emplace_back(command);
        ++given_;
    }

    void CommandLane::start()
    {
        // A worker that finds nothing, because adding the command failed, ends the lane again.
        if (!is_running_)
        {
            post();
            is_running_ = true;
        }
    }

    void CommandLane::post()
    {
        workers_.pool().post(
            [lane = shared_from_this()](WorkerPool::Worker& thread)
            {
                lane->run(thread);
            });
    }

    void CommandLane::run(WorkerPool::Worker& thread) noexcept
    {
        HostWorker worker{thread, workers_};
        while (run_batch(worker) && take_next_batch())
        {
            // Lanes take turns after every batch, so a busy one cannot keep a worker for itself.
            if (workers_.pool().has_waiting_task())
            {
                post();
                return;
            }
        }
    }

    bool CommandLane::run_batch(HostWorker& worker)
    {
        const std::vector<HostCommand>& commands = batches_[1 - given_batch_].commands;
        bool may_go_on = true;
        while (may_go_on && next_command_ < commands.size())
        {
            // The index moves first: once a wait is handed over, another worker may run the lane.
            const HostCommand& next = commands[next_command_++];
            may_go_on = std::visit(
                [this, &worker](const auto& command)
                {
                    return run_one(command, worker);
                },
                next);
        }
        return may_go_on;
    }

    template <typename Command>
    bool CommandLane::run_one(const Command& command, HostWorker& worker)
    {
        run_command(command, worker);
        return true;
    }

    bool CommandLane::run_one(const RecordCommand& command, HostWorker& /*worker*/)
    {
        if (command.time != nullptr)
        {
            *command.time = std::chrono::steady_clock::now();
        }
        progress_->reach(command.count);
        return true;
    }

    bool CommandLane::run_one(const WaitCommand& command, HostWorker& /*worker*/)
    {
        return !command.progress->call_when_reached(command.count,
                                                    [lane = shared_from_this()]
                                                    {
                                                        lane->post();
                                                    });
    }

    bool CommandLane::take_next_batch()
    {
        progress_->reach(batch_end_);
        const std::scoped_lock lock(mutex_);
        batches_[1 - given_batch_].clear();
        next_command_ = 0;
        if (batches_[given_batch_].commands.empty())
        {
            is_running_ = false;
            return false;
        }
        given_batch_ = 1 - given_batch_;
        batch_end_ = given_;
        return true;
    }
} // namespace SushiSYCL::HostBackend

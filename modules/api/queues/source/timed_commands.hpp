/**************************************************************************/
/* timed_commands.hpp                                                     */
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
 * @file timed_commands.hpp
 * @brief Declares how a queue gives a command and notes when it runs.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <utility>

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/events/times_share.hpp>
#include <SushiSYCL/host_tasks/host_tasks.hpp>
#include <SushiSYCL/shared_queue/command_times.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/command.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/mark.hpp>
#include <SushiSYCL/usm/queue_scratch.hpp>

#include "program_task.hpp"
#include "timed_task.hpp"

namespace SushiSYCL::Api
{
    /// @brief Calls @p issue with @p give, and in a timed queue with one that gives the command
    /// between two marks whose times @p times gets.
    template <typename Issue, typename Give>
    Status issue_timed(const SharedQueue& queue, const Issue& issue, const Give& give,
                       CommandTimes*& times)
    {
        times = nullptr;
        if (!queue.is_timed())
        {
            return issue(give);
        }
        TimesShare noted(new CommandTimes());
        const Status given = issue(
            [&give, &noted](Runtime::InOrderQueue& lane, Runtime::QueueScratch& scratch)
            {
                Result<Runtime::Mark> start = lane.mark();
                const Status issued = give(lane, scratch);
                noted.get()->note_marks(std::move(start), lane.mark());
                return issued;
            });
        times = given == Status::Ok ? noted.give_up() : nullptr;
        return given;
    }

    /// @brief Lets @p give issue a command, and in a timed queue between two marks whose times
    /// @p times gets.
    template <typename Give>
    Status issue_through(SharedQueue& queue, const Give& give, const Dependencies& dependencies,
                         EventTicket& ticket, CommandTimes*& times)
    {
        return issue_timed(
            queue,
            [&](const auto& timed)
            {
                return queue.issue_through(timed, dependencies, ticket);
            },
            give, times);
    }

    /// @brief Gives @p command to a lane, as `issue_through` does.
    template <Runtime::HoldableCommand Issued>
    Status issue_command(SharedQueue& queue, const Issued& command,
                         const Dependencies& dependencies, EventTicket& ticket,
                         CommandTimes*& times)
    {
        return issue_through(
            queue,
            [&command](Runtime::InOrderQueue& lane, Runtime::QueueScratch& /*scratch*/)
            {
                return lane.issue(command);
            },
            dependencies, ticket, times);
    }

    /// @brief Lets the host run @p task, and in a timed queue lets @p times get when it does.
    inline Status issue_host_task(SharedQueue& queue, Runtime::HostTasks& tasks, ProgramTask task,
                                  const Dependencies& dependencies, EventTicket& ticket,
                                  CommandTimes*& times)
    {
        times = nullptr;
        if (!queue.is_timed())
        {
            return queue.run_on_host(tasks, std::move(task), dependencies, ticket);
        }
        TimesShare noted(new CommandTimes());
        const Status given =
            queue.run_on_host(tasks, TimedTask(std::move(task), noted), dependencies, ticket);
        times = given == Status::Ok ? noted.give_up() : nullptr;
        return given;
    }
} // namespace SushiSYCL::Api

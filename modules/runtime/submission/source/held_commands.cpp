/**************************************************************************/
/* held_commands.cpp                                                      */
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
 * @file held_commands.cpp
 * @brief Implements the commands of a queue that a point holds back.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/held_commands.hpp>

#include <utility>

#include "issue_waiters.hpp"
#include "mark_record.hpp"

namespace SushiSYCL::Runtime
{
    bool HeldCommands::is_held() const noexcept
    {
        return is_held_.load(std::memory_order_acquire);
    }

    bool HeldCommands::join(HeldCommand command)
    {
        std::list<HeldCommand> added;
        added.push_back(std::move(command));
        const std::scoped_lock lock(mutex_);
        if (!is_held())
        {
            return false;
        }
        commands_.splice(commands_.end(), added);
        return true;
    }

    void HeldCommands::hold(HeldCommand command)
    {
        std::list<HeldCommand> added;
        added.push_back(std::move(command));
        bool was_held = false;
        {
            const std::scoped_lock lock(mutex_);
            commands_.splice(commands_.end(), added);
            was_held = is_held_.exchange(true, std::memory_order_relaxed);
        }
        if (!was_held)
        {
            resume();
        }
    }

    void HeldCommands::wait_until_released() const noexcept
    {
        is_held_.wait(true, std::memory_order_acquire);
        // The thread that gave the last command opens its point before it gives up the lock.
        const std::scoped_lock lock(mutex_);
    }

    void HeldCommands::list_blockers(const MarkRecord* point, std::vector<Mark>& blockers) const
    {
        const std::scoped_lock lock(mutex_);
        for (const HeldCommand& command : commands_)
        {
            if (command.behind)
            {
                blockers.push_back(*command.behind);
            }
            if (point != nullptr && command.point && &command.point->record() == point)
            {
                return;
            }
        }
    }

    void HeldCommands::resume() noexcept
    {
        const std::shared_ptr<HeldCommands> self = shared_from_this();
        bool goes_on = true;
        while (goes_on)
        {
            std::list<HeldCommand> given;
            IssueWaiters woken;
            {
                const std::scoped_lock lock(mutex_);
                give_free(given);
                goes_on = !commands_.empty() &&
                          !commands_.front().behind->record().gate.wake_when_open(self);
                // Whoever has waited for the last point gives the next command itself.
                is_held_.store(!commands_.empty(), std::memory_order_release);
                open_points(given, woken);
            }
            is_held_.notify_all();
            woken.resume_all();
        }
    }

    void HeldCommands::open_points(const std::list<HeldCommand>& given,
                                   IssueWaiters& woken) noexcept
    {
        for (const HeldCommand& command : given)
        {
            if (command.point)
            {
                command.point->record().gate.open(woken);
            }
        }
    }

    void HeldCommands::give_free(std::list<HeldCommand>& given) noexcept
    {
        while (!commands_.empty() &&
               (!commands_.front().behind || commands_.front().behind->is_issued()))
        {
            commands_.front().issue();
            given.splice(given.end(), commands_, commands_.begin());
        }
    }
} // namespace SushiSYCL::Runtime

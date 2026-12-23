/**************************************************************************/
/* access_user.cpp                                                        */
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
 * @file access_user.cpp
 * @brief Asks a command or a host access whether it has ended.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/access_user.hpp>

#include <optional>
#include <utility>

#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    AccessUser::Command::Command(SharedQueue& queue, const EventTicket& ticket) noexcept
        : name_{&queue, ticket}
    {
        queue.retain();
    }

    AccessUser::Command::Command(const Command& other) noexcept : name_(other.name_)
    {
        name_.queue->retain();
    }

    AccessUser::Command::Command(Command&& other) noexcept : name_(std::exchange(other.name_, {}))
    {
    }

    AccessUser::Command& AccessUser::Command::operator=(Command other) noexcept
    {
        std::swap(name_, other.name_);
        return *this;
    }

    AccessUser::Command::~Command()
    {
        if (name_.queue != nullptr)
        {
            name_.queue->release();
        }
    }

    const EventReference& AccessUser::Command::name() const noexcept
    {
        return name_;
    }

    AccessUser::AccessUser(SharedQueue& queue, const EventTicket& ticket) noexcept
        : use_(std::in_place_type<Command>, queue, ticket)
    {
    }

    AccessUser::AccessUser(const Runtime::Mark& begun, const Runtime::Mark& ended) noexcept
        : use_(HostUse{begun, ended})
    {
    }

    bool AccessUser::replaces(const AccessUser& earlier) const noexcept
    {
        const auto* const mine = std::get_if<Command>(&use_);
        const auto* const other = std::get_if<Command>(&earlier.use_);
        if (mine == nullptr || other == nullptr || mine->name().queue != other->name().queue)
        {
            return false;
        }
        const EventTicket& later = mine->name().ticket;
        const EventTicket& before = other->name().ticket;
        return later.submission == before.submission ||
               (later.lane == before.lane && later.lane != EventTicket::K_BESIDE_THE_LANES &&
                later.sequence >= before.sequence);
    }

    bool AccessUser::has_ended() const
    {
        if (const auto* const command = std::get_if<Command>(&use_))
        {
            const Result<bool> ended = command->name().queue->has_ended(command->name().ticket);
            return !ended || ended.value();
        }
        return std::get<HostUse>(use_).ended.is_issued();
    }

    bool AccessUser::is_held() const
    {
        if (const auto* const command = std::get_if<Command>(&use_))
        {
            const Result<std::optional<Runtime::Mark>> end =
                command->name().queue->end_of(command->name().ticket);
            return end && end.value() && !end.value()->is_issued();
        }
        return !std::get<HostUse>(use_).ended.is_issued();
    }

    Status AccessUser::wait_for_data() const
    {
        if (const auto* const command = std::get_if<Command>(&use_))
        {
            return command->name().queue->wait(command->name().ticket);
        }
        return std::get<HostUse>(use_).begun.wait();
    }

    void AccessUser::list(std::vector<EventReference>& events, MarkList& marks) const
    {
        if (const auto* const command = std::get_if<Command>(&use_))
        {
            events.push_back(command->name());
            return;
        }
        marks.marks.push_back(std::get<HostUse>(use_).ended);
    }

    SharedQueue* AccessUser::queue() const noexcept
    {
        const auto* const command = std::get_if<Command>(&use_);
        return command == nullptr ? nullptr : command->name().queue;
    }
} // namespace SushiSYCL::Api

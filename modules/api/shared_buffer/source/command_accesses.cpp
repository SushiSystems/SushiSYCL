/**************************************************************************/
/* command_accesses.cpp                                                   */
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
 * @file command_accesses.cpp
 * @brief Orders a command behind the earlier users of its buffers.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/command_accesses.hpp>

#include <algorithm>
#include <functional>
#include <iterator>
#include <utility>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include "shared_buffer_log_category.hpp"

namespace SushiSYCL::Api
{
    Result<std::unique_ptr<CommandAccesses>>
    CommandAccesses::begin(SharedQueue& queue, std::span<const BufferAccess> accesses,
                           const Dependencies& others)
    {
        if (!accesses.empty() && queue.recorder() != nullptr)
        {
            SY_LOG_ERROR(K_SHARED_BUFFER_LOG_CATEGORY,
                         "a graph cannot keep up with a buffer, whose memory moves; a command with "
                         "{} accessors is refused while its queue records",
                         accesses.size());
            return Status::GraphMisuse;
        }
        std::unique_ptr<CommandAccesses> made(new CommandAccesses(queue, accesses));
        if (const Status prepared = made->prepare(others); prepared != Status::Ok)
        {
            return prepared;
        }
        return made;
    }

    CommandAccesses::CommandAccesses(SharedQueue& queue, std::span<const BufferAccess> accesses)
        : queue_(queue), accesses_(accesses)
    {
        std::vector<SharedBuffer*> buffers;
        buffers.reserve(accesses.size());
        std::ranges::transform(accesses, std::back_inserter(buffers), &BufferAccess::buffer);
        // Every thread locks in the order of the addresses, so no two wait for each other.
        std::ranges::sort(buffers, std::less<>());
        const auto same = std::ranges::unique(buffers);
        buffers.erase(same.begin(), same.end());
        // A program may hold its mutex for long, so all of them come before the first lock.
        for (const SharedBuffer* const buffer : buffers)
        {
            if (MutexUse use = buffer->begin_use(); use.has_mutex())
            {
                uses_.push_back(std::move(use));
            }
        }
        locks_.reserve(buffers.size());
        for (SharedBuffer* const buffer : buffers)
        {
            locks_.emplace_back(*buffer);
        }
    }

    Status CommandAccesses::prepare(const Dependencies& others)
    {
        for (const BufferAccess& access : accesses_)
        {
            const Status prepared = access.buffer->prepare(access, &queue_, earlier_, replaced_);
            if (prepared != Status::Ok)
            {
                return prepared;
            }
        }
        dependencies_ = earlier_.list_with(others);
        return Status::Ok;
    }

    const Dependencies& CommandAccesses::dependencies() const noexcept
    {
        return dependencies_;
    }

    void CommandAccesses::enter(const EventTicket& ticket)
    {
        const AccessUser command(queue_, ticket);
        for (const BufferAccess& access : accesses_)
        {
            access.buffer->enter(access, &queue_, command, replaced_);
        }
    }
} // namespace SushiSYCL::Api

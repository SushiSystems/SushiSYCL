/**************************************************************************/
/* recorded_command.hpp                                                   */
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
 * @file recorded_command.hpp
 * @brief Gives a queue a command that uses buffers.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/buffer_requests/buffer_access.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/shared_buffer/command_accesses.hpp>
#include <SushiSYCL/shared_buffer/shared_buffer.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

/// @brief Is a copy of one byte, which stands for the command itself among other copies.
inline constexpr SushiSYCL::Runtime::CopyCommand K_BUFFER_COMMAND{nullptr, nullptr, 1};

/**
 * @brief Gives @p queue the command above with @p accesses and enters it in their buffers.
 *
 * @param ticket Gets the name of the command.
 * @return The first failure on the way.
 */
[[nodiscard]] inline SushiSYCL::Status
give_command(SushiSYCL::Api::SharedQueue& queue,
             const std::vector<SushiSYCL::Api::BufferAccess>& accesses,
             SushiSYCL::Api::EventTicket& ticket)
{
    using SushiSYCL::Status;
    for (const SushiSYCL::Api::BufferAccess& access : accesses)
    {
        const Status placed = access.buffer->place(&queue.device()).status();
        if (placed != Status::Ok)
        {
            return placed;
        }
    }
    const auto begun = SushiSYCL::Api::CommandAccesses::begin(queue, accesses, {});
    if (!begun)
    {
        return begun.status();
    }
    const Status given = queue.issue(K_BUFFER_COMMAND, begun.value()->dependencies(), ticket);
    if (given == Status::Ok)
    {
        begun.value()->enter(ticket);
    }
    return given;
}

/**************************************************************************/
/* shared_queue_access.cpp                                                */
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
 * @file shared_queue_access.cpp
 * @brief Shares queues with the program and waits for their commands.
 * @author Mustafa Garip
 */

#include <SushiSYCL/events/shared_queue_access.hpp>

#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    void retain_queue(SharedQueue& queue) noexcept
    {
        queue.retain();
    }

    void release_queue(SharedQueue& queue) noexcept
    {
        queue.release();
    }

    std::uint32_t backend_of_queue(const SharedQueue& queue) noexcept
    {
        return queue.device().backend;
    }

    QueueCallbacks callbacks_of_queue(const SharedQueue& queue) noexcept
    {
        return queue.callbacks();
    }

    Status wait_for_event(SharedQueue& queue, const EventTicket& ticket) noexcept
    {
        return at_boundary("the wait for an event",
                           [&]
                           {
                               queue.wait(ticket);
                               return Status::Ok;
                           });
    }

    Status has_event_ended(SharedQueue& queue, const EventTicket& ticket, bool& has_ended) noexcept
    {
        return at_boundary("a query of an event",
                           [&]
                           {
                               const Result<bool> known = queue.has_ended(ticket);
                               has_ended = known && known.value();
                               return known.status();
                           });
    }

    Status wait_for_queue(SharedQueue& queue) noexcept
    {
        return at_boundary("the wait for a queue",
                           [&]
                           {
                               queue.wait_for_all();
                               return Status::Ok;
                           });
    }

    Status take_failures(SharedQueue& queue, Status* failures, std::size_t capacity,
                         std::size_t& count) noexcept
    {
        return at_boundary("the search for failures",
                           [&]
                           {
                               count = queue.take_failures(failures, capacity);
                               return Status::Ok;
                           });
    }
} // namespace SushiSYCL::Api

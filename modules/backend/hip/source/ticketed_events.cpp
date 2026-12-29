/**************************************************************************/
/* ticketed_events.cpp                                                    */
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
 * @file ticketed_events.cpp
 * @brief Checks the ticket of an event that counts as reached.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "ticketed_events.hpp"

#include <new>
#include <utility>

#include "ticketed_event.hpp"

namespace SushiSYCL::HipBackend
{
    namespace
    {
        /// @brief Returns what @p event names.
        TicketedEvent& named_by(GpuBackend::EventHandle event) noexcept
        {
            return *GpuBackend::object_of<TicketedEvent*>(event);
        }
    } // namespace

    TicketedEvents::TicketedEvents(std::unique_ptr<GpuBackend::EventCalls> events,
                                   std::shared_ptr<CompletionTickets> tickets) noexcept
        : tickets_(std::move(tickets)), events_(std::move(events))
    {
    }

    Result<GpuBackend::EventHandle> TicketedEvents::create_event(Runtime::MarkerTiming timing)
    {
        std::unique_ptr<TicketedEvent> made(new (std::nothrow) TicketedEvent());
        if (made == nullptr)
        {
            return Status::OutOfHostMemory;
        }
        const Result<TicketSlot*> slot = tickets_->take();
        if (!slot)
        {
            return slot.status();
        }
        const Result<GpuBackend::EventHandle> event = events_->create_event(timing);
        if (!event)
        {
            tickets_->give_back(slot.value());
            return event.status();
        }
        made->event = event.value();
        made->slot = slot.value();
        return GpuBackend::handle_of<GpuBackend::EventHandle>(made.release());
    }

    void TicketedEvents::destroy_event(GpuBackend::EventHandle event) noexcept
    {
        const std::unique_ptr<TicketedEvent> gone(&named_by(event));
        events_->destroy_event(gone->event);
        tickets_->give_back(gone->slot);
    }

    Result<bool> TicketedEvents::is_reached(GpuBackend::EventHandle event)
    {
        const TicketedEvent& asked = named_by(event);
        const Result<bool> reached = events_->is_reached(asked.event);
        if (!reached || !reached.value())
        {
            return reached;
        }
        if (const Status ran = tickets_->check(*asked.slot); ran != Status::Ok)
        {
            return ran;
        }
        return true;
    }

    Status TicketedEvents::wait(GpuBackend::EventHandle event)
    {
        const TicketedEvent& awaited = named_by(event);
        const Status ended = events_->wait(awaited.event);
        return ended == Status::Ok ? tickets_->check(*awaited.slot) : ended;
    }

    Result<float> TicketedEvents::milliseconds_between(GpuBackend::EventHandle start,
                                                       GpuBackend::EventHandle end)
    {
        return events_->milliseconds_between(named_by(start).event, named_by(end).event);
    }
} // namespace SushiSYCL::HipBackend

/**************************************************************************/
/* ticketed_streams.cpp                                                   */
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
 * @file ticketed_streams.cpp
 * @brief Writes tickets into streams before a wait and before an event.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "ticketed_streams.hpp"

#include <utility>

#include "ticketed_event.hpp"

namespace SushiSYCL::HipBackend
{
    TicketedStreams::TicketedStreams(std::unique_ptr<GpuBackend::StreamCalls> streams,
                                     std::shared_ptr<CompletionTickets> tickets) noexcept
        : tickets_(std::move(tickets)), streams_(std::move(streams))
    {
    }

    Runtime::GridLimits TicketedStreams::grid_limits() const noexcept
    {
        return streams_->grid_limits();
    }

    Status TicketedStreams::launch(GpuBackend::StreamHandle stream,
                                   const GpuBackend::GridLaunch& launch)
    {
        return streams_->launch(stream, launch);
    }

    Status TicketedStreams::copy(GpuBackend::StreamHandle stream, void* destination,
                                 const void* source, std::size_t size)
    {
        return streams_->copy(stream, destination, source, size);
    }

    Status TicketedStreams::copy_rows(GpuBackend::StreamHandle stream,
                                      const GpuBackend::RowCopy& rows)
    {
        return streams_->copy_rows(stream, rows);
    }

    Status TicketedStreams::set(GpuBackend::StreamHandle stream, void* destination,
                                Runtime::SetPattern pattern, std::size_t count)
    {
        return streams_->set(stream, destination, pattern, count);
    }

    Result<GpuBackend::StreamHandle> TicketedStreams::create_stream()
    {
        return streams_->create_stream();
    }

    void TicketedStreams::destroy_stream(GpuBackend::StreamHandle stream) noexcept
    {
        streams_->destroy_stream(stream);
    }

    Status TicketedStreams::synchronise(GpuBackend::StreamHandle stream)
    {
        const Result<TicketSlot*> slot = tickets_->take();
        const Status written = slot ? tickets_->write(stream, *slot.value()) : slot.status();
        // The caller frees memory after this call, so it waits also when no ticket was written.
        Status ended = streams_->synchronise(stream);
        if (ended == Status::Ok)
        {
            ended = written == Status::Ok ? tickets_->check(*slot.value()) : written;
        }
        if (slot)
        {
            tickets_->give_back(slot.value());
        }
        return ended;
    }

    Status TicketedStreams::wait_for(GpuBackend::StreamHandle stream,
                                     GpuBackend::EventHandle event)
    {
        return streams_->wait_for(stream, GpuBackend::object_of<TicketedEvent*>(event)->event);
    }

    Status TicketedStreams::record(GpuBackend::StreamHandle stream, GpuBackend::EventHandle event)
    {
        const TicketedEvent& recorded = *GpuBackend::object_of<TicketedEvent*>(event);
        const Status written = tickets_->write(stream, *recorded.slot);
        return written == Status::Ok ? streams_->record(stream, recorded.event) : written;
    }
} // namespace SushiSYCL::HipBackend

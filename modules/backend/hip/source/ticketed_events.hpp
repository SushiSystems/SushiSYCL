/**************************************************************************/
/* ticketed_events.hpp                                                    */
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
 * @file ticketed_events.hpp
 * @brief Declares TicketedEvents, which believes a wait only with its ticket.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/gpu_driver/event_calls.hpp>

#include "completion_tickets.hpp"

namespace SushiSYCL::HipBackend
{
    /// @brief Adds a ticket to the events of other calls; `TicketedStreams` records them.
    class TicketedEvents final : public GpuBackend::EventCalls
    {
        public:
            /// @brief Makes events through @p events with tickets of @p tickets.
            TicketedEvents(std::unique_ptr<GpuBackend::EventCalls> events,
                           std::shared_ptr<CompletionTickets> tickets) noexcept;

            [[nodiscard]] Result<GpuBackend::EventHandle>
            create_event(Runtime::MarkerTiming timing) override;

            void destroy_event(GpuBackend::EventHandle event) noexcept override;

            [[nodiscard]] Result<bool> is_reached(GpuBackend::EventHandle event) override;

            Status wait(GpuBackend::EventHandle event) override;

            [[nodiscard]] Result<float> milliseconds_between(GpuBackend::EventHandle start,
                                                             GpuBackend::EventHandle end) override;

        private:
            std::shared_ptr<CompletionTickets> tickets_;
            std::unique_ptr<GpuBackend::EventCalls> events_;
    };
} // namespace SushiSYCL::HipBackend

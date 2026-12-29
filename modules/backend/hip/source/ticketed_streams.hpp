/**************************************************************************/
/* ticketed_streams.hpp                                                   */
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
 * @file ticketed_streams.hpp
 * @brief Declares TicketedStreams, which writes a ticket behind what is waited for.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <cstddef>
#include <memory>

#include <SushiSYCL/gpu_driver/stream_calls.hpp>

#include "completion_tickets.hpp"

namespace SushiSYCL::HipBackend
{
    /// @brief Adds tickets to the streams of other calls; its events are those of `TicketedEvents`.
    class TicketedStreams final : public GpuBackend::StreamCalls
    {
        public:
            /// @brief Gives commands to @p streams with tickets of @p tickets.
            TicketedStreams(std::unique_ptr<GpuBackend::StreamCalls> streams,
                            std::shared_ptr<CompletionTickets> tickets) noexcept;

            [[nodiscard]] Runtime::GridLimits grid_limits() const noexcept override;

            Status launch(GpuBackend::StreamHandle stream,
                          const GpuBackend::GridLaunch& launch) override;

            Status copy(GpuBackend::StreamHandle stream, void* destination, const void* source,
                        std::size_t size) override;

            Status copy_rows(GpuBackend::StreamHandle stream,
                             const GpuBackend::RowCopy& rows) override;

            Status set(GpuBackend::StreamHandle stream, void* destination,
                       Runtime::SetPattern pattern, std::size_t count) override;

            [[nodiscard]] Result<GpuBackend::StreamHandle> create_stream() override;

            void destroy_stream(GpuBackend::StreamHandle stream) noexcept override;

            Status synchronise(GpuBackend::StreamHandle stream) override;

            Status wait_for(GpuBackend::StreamHandle stream,
                            GpuBackend::EventHandle event) override;

            Status record(GpuBackend::StreamHandle stream, GpuBackend::EventHandle event) override;

        private:
            std::shared_ptr<CompletionTickets> tickets_;
            std::unique_ptr<GpuBackend::StreamCalls> streams_;
    };
} // namespace SushiSYCL::HipBackend

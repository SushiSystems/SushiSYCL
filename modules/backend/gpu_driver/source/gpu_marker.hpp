/**************************************************************************/
/* gpu_marker.hpp                                                         */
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
 * @file gpu_marker.hpp
 * @brief Declares the marker over an event of a GPU's driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <chrono>
#include <memory>

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/event_calls.hpp>
#include <SushiSYCL/gpu_driver/stream_calls.hpp>

#include "event_clock.hpp"

namespace SushiSYCL::GpuBackend
{
    /// @brief Owns one event.
    class GpuMarker final : public Runtime::OwnObject<GpuMarker, Runtime::Marker>
    {
        public:
            /// @brief Takes over @p event of @p events.
            /// @param clock Times the event; null for an untimed one.
            GpuMarker(EventCalls& events, EventHandle event, EventClock* clock) noexcept;
            GpuMarker(const GpuMarker&) = delete;
            GpuMarker& operator=(const GpuMarker&) = delete;
            GpuMarker(GpuMarker&&) = delete;
            GpuMarker& operator=(GpuMarker&&) = delete;
            ~GpuMarker() override;

            [[nodiscard]] Result<bool> is_reached() const override;
            Status wait() const override;
            [[nodiscard]] Result<std::chrono::nanoseconds>
            elapsed_since(const Runtime::Marker& earlier) const override;
            [[nodiscard]] Result<std::chrono::steady_clock::time_point> reached_at() const override;

            /// @brief Records the event behind the commands of @p stream.
            Status record_on(StreamCalls& streams, StreamHandle stream);

            /// @brief Returns the event.
            [[nodiscard]] EventHandle event() const noexcept;

        private:
            EventCalls& events_;
            EventHandle event_;
            EventClock* clock_;
            std::shared_ptr<const ClockReference> reference_;
    };
} // namespace SushiSYCL::GpuBackend

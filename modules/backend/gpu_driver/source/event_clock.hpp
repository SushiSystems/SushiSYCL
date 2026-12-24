/**************************************************************************/
/* event_clock.hpp                                                        */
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
 * @file event_clock.hpp
 * @brief Declares the clock that puts the events of a device on the host's time.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <chrono>
#include <memory>
#include <mutex>
#include <optional>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/event_calls.hpp>
#include <SushiSYCL/gpu_driver/stream_calls.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Holds an event whose time on the host's clock is known.
    class ClockReference final
    {
        public:
            /// @brief Takes over @p event of @p events, reached at @p time.
            ClockReference(EventCalls& events, EventHandle event,
                           std::chrono::steady_clock::time_point time) noexcept;
            ClockReference(const ClockReference&) = delete;
            ClockReference& operator=(const ClockReference&) = delete;
            ClockReference(ClockReference&&) = delete;
            ClockReference& operator=(ClockReference&&) = delete;
            ~ClockReference();

            /// @brief Returns when the event was reached.
            [[nodiscard]] std::chrono::steady_clock::time_point time() const noexcept;

            /// @brief Returns when the reached event @p event, recorded after this one, was
            /// reached.
            [[nodiscard]] Result<std::chrono::steady_clock::time_point>
            time_of(EventHandle event) const;

        private:
            EventCalls& events_;
            EventHandle event_;
            std::chrono::steady_clock::time_point time_;
    };

    /**
     * @brief Gives each timed marker a reference recorded shortly before it.
     *
     * The driver tells the time between two events as a `float` of milliseconds, which is exact to
     * 0.12 µs up to two seconds and gets coarser after. Any thread may call it.
     */
    class EventClock final
    {
        public:
            /// @brief Says how old the reference of a new marker may be.
            static constexpr std::chrono::seconds K_LONGEST_USE{1};

            /// @brief Takes its references from @p events on a stream of its own of @p streams.
            EventClock(StreamCalls& streams, EventCalls& events) noexcept;
            EventClock(const EventClock&) = delete;
            EventClock& operator=(const EventClock&) = delete;
            EventClock(EventClock&&) = delete;
            EventClock& operator=(EventClock&&) = delete;
            ~EventClock();

            /// @brief Returns a reference for an event recorded from now on.
            [[nodiscard]] Result<std::shared_ptr<const ClockReference>> reference();

        private:
            /// @brief Records an event on the idle stream and reads the host's clock around it.
            [[nodiscard]] Result<std::shared_ptr<const ClockReference>> take_reference();

            StreamCalls& streams_;
            EventCalls& events_;
            std::mutex mutex_;
            std::optional<StreamHandle> stream_;
            std::shared_ptr<const ClockReference> latest_;
    };
} // namespace SushiSYCL::GpuBackend

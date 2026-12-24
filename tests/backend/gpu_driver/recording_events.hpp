/**************************************************************************/
/* recording_events.hpp                                                   */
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
 * @file recording_events.hpp
 * @brief Declares events that answer from a record.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/gpu_driver/event_calls.hpp>

#include "driver_record.hpp"

/// @brief Answers about every event from a `DriverRecord`.
class RecordingEvents final : public SushiSYCL::GpuBackend::EventCalls
{
        using EventHandle = SushiSYCL::GpuBackend::EventHandle;

    public:
        /// @brief Writes to @p record, which outlives the object.
        explicit RecordingEvents(DriverRecord& record) : record_(record)
        {
        }

        SushiSYCL::Result<EventHandle> create_event(SushiSYCL::Runtime::MarkerTiming) override
        {
            return record_.create<EventHandle>("create_event");
        }

        void destroy_event(EventHandle) noexcept override
        {
            static_cast<void>(record_.note("destroy_event"));
        }

        SushiSYCL::Result<bool> is_reached(EventHandle) override
        {
            return record_.is_event_reached;
        }

        SushiSYCL::Status wait(EventHandle) override
        {
            return record_.note("wait");
        }

        SushiSYCL::Result<float> milliseconds_between(EventHandle, EventHandle) override
        {
            return record_.milliseconds;
        }

    private:
        DriverRecord& record_;
};

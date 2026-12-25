/**************************************************************************/
/* gpu_marker.cpp                                                         */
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
 * @file gpu_marker.cpp
 * @brief Asks the driver about the event of a marker.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_marker.hpp"

#include <ratio>
#include <utility>

namespace SushiSYCL::GpuBackend
{
    GpuMarker::GpuMarker(EventCalls& events, EventHandle event, EventClock* clock) noexcept
        : events_(events), event_(event), clock_(clock)
    {
    }

    GpuMarker::~GpuMarker()
    {
        events_.destroy_event(event_);
    }

    Result<bool> GpuMarker::is_reached() const
    {
        return events_.is_reached(event_);
    }

    Status GpuMarker::wait() const
    {
        return events_.wait(event_);
    }

    Result<std::chrono::nanoseconds> GpuMarker::elapsed_since(const Runtime::Marker& earlier) const
    {
        const Result<const GpuMarker*> start = earlier.as_own<GpuMarker>();
        if (!start)
        {
            return start.status();
        }
        if (clock_ == nullptr || start.value()->clock_ == nullptr)
        {
            return Status::Unsupported;
        }
        const Result<float> elapsed = events_.milliseconds_between(start.value()->event_, event_);
        if (!elapsed)
        {
            return elapsed.status();
        }
        const std::chrono::duration<double, std::milli> since(elapsed.value());
        return std::chrono::duration_cast<std::chrono::nanoseconds>(since);
    }

    Result<std::chrono::steady_clock::time_point> GpuMarker::reached_at() const
    {
        if (reference_ == nullptr)
        {
            return Status::Unsupported;
        }
        return reference_->time_of(event_);
    }

    Status GpuMarker::record_on(StreamCalls& streams, StreamHandle stream)
    {
        if (clock_ != nullptr)
        {
            Result<std::shared_ptr<const ClockReference>> reference = clock_->reference();
            if (!reference)
            {
                return reference.status();
            }
            reference_ = std::move(reference).value();
        }
        return streams.record(stream, event_);
    }

    EventHandle GpuMarker::event() const noexcept
    {
        return event_;
    }
} // namespace SushiSYCL::GpuBackend

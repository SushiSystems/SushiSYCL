/**************************************************************************/
/* event_clock.cpp                                                        */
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
 * @file event_clock.cpp
 * @brief Takes references on an idle stream, where an event is reached at once.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "event_clock.hpp"

#include <new>
#include <ratio>

namespace SushiSYCL::GpuBackend
{
    ClockReference::ClockReference(EventCalls& events, EventHandle event,
                                   std::chrono::steady_clock::time_point time) noexcept
        : events_(events), event_(event), time_(time)
    {
    }

    ClockReference::~ClockReference()
    {
        events_.destroy_event(event_);
    }

    std::chrono::steady_clock::time_point ClockReference::time() const noexcept
    {
        return time_;
    }

    Result<std::chrono::steady_clock::time_point> ClockReference::time_of(EventHandle event) const
    {
        const Result<float> elapsed = events_.milliseconds_between(event_, event);
        if (!elapsed)
        {
            return elapsed.status();
        }
        const std::chrono::duration<double, std::milli> since(elapsed.value());
        return time_ + std::chrono::duration_cast<std::chrono::steady_clock::duration>(since);
    }

    EventClock::EventClock(StreamCalls& streams, EventCalls& events) noexcept
        : streams_(streams), events_(events)
    {
    }

    EventClock::~EventClock()
    {
        if (stream_)
        {
            streams_.destroy_stream(*stream_);
        }
    }

    Result<std::shared_ptr<const ClockReference>> EventClock::reference()
    {
        const std::lock_guard lock(mutex_);
        const auto now = std::chrono::steady_clock::now();
        if (latest_ == nullptr || now - latest_->time() > K_LONGEST_USE)
        {
            Result<std::shared_ptr<const ClockReference>> taken = take_reference();
            if (!taken)
            {
                return taken;
            }
            latest_ = std::move(taken).value();
        }
        return latest_;
    }

    Result<std::shared_ptr<const ClockReference>> EventClock::take_reference()
    {
        if (!stream_)
        {
            const Result<StreamHandle> stream = streams_.create_stream();
            if (!stream)
            {
                return stream.status();
            }
            stream_ = stream.value();
        }
        const Result<EventHandle> event = events_.create_event(Runtime::MarkerTiming::Timed);
        if (!event)
        {
            return event.status();
        }
        const auto before = std::chrono::steady_clock::now();
        Status status = streams_.record(*stream_, event.value());
        if (status == Status::Ok)
        {
            status = events_.wait(event.value());
        }
        const auto after = std::chrono::steady_clock::now();
        if (status != Status::Ok)
        {
            events_.destroy_event(event.value());
            return status;
        }
        try
        {
            return std::shared_ptr<const ClockReference>(std::make_shared<ClockReference>(
                events_, event.value(), before + (after - before) / 2));
        }
        catch (const std::bad_alloc&)
        {
            events_.destroy_event(event.value());
            return Status::OutOfHostMemory;
        }
    }
} // namespace SushiSYCL::GpuBackend

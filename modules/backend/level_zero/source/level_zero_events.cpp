/**************************************************************************/
/* level_zero_events.cpp                                                  */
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
 * @file level_zero_events.cpp
 * @brief Makes the events of markers and asks them.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_events.hpp"

#include <new>
#include <utility>

#include "marker_event.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    using GpuBackend::EventHandle;

    LevelZeroEvents::LevelZeroEvents(std::shared_ptr<LevelZeroContext> context,
                                     const DeviceClock& clock) noexcept
        : context_(std::move(context)), clock_(clock)
    {
    }

    Result<EventHandle> LevelZeroEvents::create_event(Runtime::MarkerTiming timing)
    {
        const auto* const event =
            new (std::nothrow) MarkerEvent(context_->api(), context_->events(), timing);
        if (event == nullptr)
        {
            return Status::OutOfHostMemory;
        }
        return GpuBackend::handle_of<EventHandle>(event);
    }

    void LevelZeroEvents::destroy_event(EventHandle event) noexcept
    {
        delete &event_of(event);
    }

    Result<bool> LevelZeroEvents::is_reached(EventHandle event)
    {
        return event_of(event).is_reached();
    }

    Status LevelZeroEvents::wait(EventHandle event)
    {
        return event_of(event).wait();
    }

    Result<float> LevelZeroEvents::milliseconds_between(EventHandle start, EventHandle end)
    {
        return static_cast<float>(
            clock_.milliseconds(event_of(start).ticks(), event_of(end).ticks()));
    }
} // namespace SushiSYCL::LevelZeroBackend

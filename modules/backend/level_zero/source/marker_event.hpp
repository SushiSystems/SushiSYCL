/**************************************************************************/
/* marker_event.hpp                                                       */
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
 * @file marker_event.hpp
 * @brief Declares MarkerEvent, the event of a marker.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstdint>
#include <memory>

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

#include "command_stream.hpp"
#include "event_pool.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /**
     * @brief Is the event of a marker.
     *
     * Level Zero signals an event once, so a marker holds a new one after every record, and none
     * before the first.
     */
    class MarkerEvent final
    {
        public:
            /// @brief Takes events from @p pool, whose functions are in @p api; both outlive it.
            MarkerEvent(const LevelZeroApi& api, EventPool& pool,
                        Runtime::MarkerTiming timing) noexcept;

            /// @brief Records the marker behind the commands given to @p stream so far.
            Status record(CommandStream& stream);

            /// @brief Holds the commands that follow in @p stream, whose events are from @p pool,
            /// until the marker is reached.
            Status hold(CommandStream& stream, const EventPool& pool) const;

            /// @brief Returns whether the last record is reached.
            [[nodiscard]] Result<bool> is_reached() const;

            /// @brief Blocks the calling thread until the last record is reached.
            Status wait() const;

            /// @brief Returns the ticks of the device's timer at the last record, which was timed.
            [[nodiscard]] std::uint64_t ticks() const noexcept;

        private:
            const LevelZeroApi& api_;
            EventPool& pool_;
            Runtime::MarkerTiming timing_;
            std::shared_ptr<EventUse> use_;
    };

    /// @brief Returns the marker's event @p handle names.
    [[nodiscard]] inline MarkerEvent& event_of(GpuBackend::EventHandle handle) noexcept
    {
        return *GpuBackend::object_of<MarkerEvent*>(handle);
    }
} // namespace SushiSYCL::LevelZeroBackend

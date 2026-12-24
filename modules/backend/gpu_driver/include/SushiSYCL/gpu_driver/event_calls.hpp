/**************************************************************************/
/* event_calls.hpp                                                        */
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
 * @file event_calls.hpp
 * @brief Declares the calls of a GPU's driver that ask about an event.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Creates and asks events of one device; a failure is logged, and any thread may call
    /// it.
    class EventCalls
    {
        public:
            virtual ~EventCalls() = default;

            /// @brief Creates an event nobody has recorded, which counts as reached.
            [[nodiscard]] virtual Result<EventHandle>
            create_event(Runtime::MarkerTiming timing) = 0;

            /// @brief Destroys @p event; the driver keeps what a stream still needs of it.
            virtual void destroy_event(EventHandle event) noexcept = 0;

            /// @brief Returns whether its stream has reached @p event.
            [[nodiscard]] virtual Result<bool> is_reached(EventHandle event) = 0;

            /// @brief Blocks the calling thread until @p event is reached.
            virtual Status wait(EventHandle event) = 0;

            /// @brief Returns the milliseconds from @p start to @p end.
            /// @pre Both are timed, recorded and reached.
            [[nodiscard]] virtual Result<float> milliseconds_between(EventHandle start,
                                                                     EventHandle end) = 0;
    };
} // namespace SushiSYCL::GpuBackend

/**************************************************************************/
/* marker.hpp                                                             */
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
 * @file marker.hpp
 * @brief Declares a point in a stream's order.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <chrono>
#include <cstdint>

#include <SushiSYCL/backend_interface/backend_object.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Says whether a marker keeps the time at which it was reached.
    enum class MarkerTiming : std::uint8_t
    {
        Untimed, /**< It only orders work. */
        Timed,   /**< It also keeps the time. */
    };

    /**
     * @brief Marks the point of a stream at which it was last recorded.
     *
     * A marker nobody recorded counts as reached. It may be recorded again once its point is
     * reached, and it may outlive the stream. Any thread may call it, but none while a stream records
     * it.
     */
    class Marker : public BackendObject
    {
        public:
            /// @brief Returns whether the stream has reached the point.
            [[nodiscard]] virtual Result<bool> is_reached() const = 0;

            /// @brief Blocks the calling thread until the stream has reached the point.
            virtual Status wait() const = 0;

            /**
             * @brief Returns the time from @p earlier to this marker.
             *
             * @pre Both markers belong to one device and are recorded and reached.
             * @return `Status::Unsupported` when either marker is untimed, and `Status::ForeignObject`
             *         when another backend made @p earlier.
             */
            [[nodiscard]] virtual Result<std::chrono::nanoseconds>
            elapsed_since(const Marker& earlier) const = 0;

            /**
             * @brief Returns when the marker was reached, on the clock of the host.
             *
             * `elapsed_since` is more exact for the time between two markers of a device.
             *
             * @pre The marker is recorded and reached.
             * @return `Status::Unsupported` when the marker is untimed.
             */
            [[nodiscard]] virtual Result<std::chrono::steady_clock::time_point>
            reached_at() const = 0;
    };
} // namespace SushiSYCL::Runtime

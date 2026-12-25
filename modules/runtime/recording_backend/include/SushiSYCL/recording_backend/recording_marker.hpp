/**************************************************************************/
/* recording_marker.hpp                                                   */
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
 * @file recording_marker.hpp
 * @brief Declares a marker that is reached when its recording says so.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#pragma once

#include <chrono>

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::RecordingBackend
{
    /// @brief Answers from a recording; the time of a timed one is its number in nanoseconds.
    class RecordingMarker final : public Runtime::OwnObject<RecordingMarker, Runtime::Marker>
    {
        public:
            /// @brief Is the marker @p number of @p recording, which outlives it.
            RecordingMarker(Recording& recording, int number,
                            Runtime::MarkerTiming timing) noexcept;

            [[nodiscard]] Result<bool> is_reached() const override;
            Status wait() const override;
            [[nodiscard]] Result<std::chrono::nanoseconds>
            elapsed_since(const Runtime::Marker& earlier) const override;
            [[nodiscard]] Result<std::chrono::steady_clock::time_point> reached_at() const override;

            /// @brief Returns the number of the marker, counted from 1.
            [[nodiscard]] int number() const noexcept;

        private:
            Recording& recording_;
            int number_;
            Runtime::MarkerTiming timing_;
    };
} // namespace SushiSYCL::RecordingBackend

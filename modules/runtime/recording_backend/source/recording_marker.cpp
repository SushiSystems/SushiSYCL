/**************************************************************************/
/* recording_marker.cpp                                                   */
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
 * @file recording_marker.cpp
 * @brief Implements the marker that is reached when its recording says so.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_marker.hpp>

namespace SushiSYCL::RecordingBackend
{
    RecordingMarker::RecordingMarker(Recording& recording, int number,
                                     Runtime::MarkerTiming timing) noexcept
        : recording_(recording), number_(number), timing_(timing)
    {
    }

    Result<bool> RecordingMarker::is_reached() const
    {
        ++recording_.questions;
        if (recording_.marker != Status::Ok)
        {
            return recording_.marker;
        }
        return recording_.is_reached;
    }

    Status RecordingMarker::wait() const
    {
        ++recording_.waits;
        return recording_.marker;
    }

    Result<std::chrono::nanoseconds>
    RecordingMarker::elapsed_since(const Runtime::Marker& earlier) const
    {
        const Result<std::chrono::steady_clock::time_point> start = earlier.reached_at();
        const Result<std::chrono::steady_clock::time_point> end = reached_at();
        if (!start || !end)
        {
            return start ? end.status() : start.status();
        }
        return end.value() - start.value();
    }

    Result<std::chrono::steady_clock::time_point> RecordingMarker::reached_at() const
    {
        if (timing_ == Runtime::MarkerTiming::Untimed)
        {
            return Status::Unsupported;
        }
        return std::chrono::steady_clock::time_point(std::chrono::nanoseconds(number_));
    }

    int RecordingMarker::number() const noexcept
    {
        return number_;
    }
} // namespace SushiSYCL::RecordingBackend

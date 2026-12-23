/**************************************************************************/
/* recording_stream.cpp                                                   */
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
 * @file recording_stream.cpp
 * @brief Implements the stream that writes its commands down.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_stream.hpp>

#include <mutex>
#include <utility>

#include <SushiSYCL/recording_backend/recording_marker.hpp>

namespace SushiSYCL::RecordingBackend
{
    namespace
    {
        /// @brief Returns the number of @p marker as text.
        std::string number_of(const Runtime::Marker& marker)
        {
            return std::to_string(static_cast<const RecordingMarker&>(marker).number());
        }
    } // namespace

    RecordingStream::RecordingStream(Recording& recording) noexcept : recording_(recording)
    {
    }

    Status RecordingStream::launch(const Runtime::KernelLaunch& launch)
    {
        return note("launch " + std::to_string(launch.global_range[2]));
    }

    Status RecordingStream::copy(void* /*destination*/, const void* /*source*/, std::size_t size)
    {
        return note("copy " + std::to_string(size));
    }

    Status RecordingStream::copy_strided(const Runtime::StridedCopy& copy)
    {
        return note("copy rows " + std::to_string(copy.row_count));
    }

    Status RecordingStream::set(void* /*destination*/, Runtime::SetPattern /*pattern*/,
                                std::size_t count)
    {
        return note("set " + std::to_string(count));
    }

    Status RecordingStream::wait_for(const Runtime::Marker& marker)
    {
        return note("wait for " + number_of(marker));
    }

    Status RecordingStream::record(Runtime::Marker& marker)
    {
        return note("record " + number_of(marker));
    }

    Status RecordingStream::synchronise()
    {
        const std::scoped_lock lock(recording_.writing);
        ++recording_.synchronisations;
        return recording_.end;
    }

    Status RecordingStream::note(std::string call)
    {
        const std::scoped_lock lock(recording_.writing);
        recording_.calls.push_back(std::move(call));
        if (recording_.answers.empty())
        {
            return Status::Ok;
        }
        const Status answer = recording_.answers.front();
        recording_.answers.pop_front();
        return answer;
    }
} // namespace SushiSYCL::RecordingBackend

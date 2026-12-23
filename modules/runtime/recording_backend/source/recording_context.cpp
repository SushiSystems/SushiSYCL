/**************************************************************************/
/* recording_context.cpp                                                  */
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
 * @file recording_context.cpp
 * @brief Implements the context over one recording.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_context.hpp>

#include <mutex>

#include <SushiSYCL/recording_backend/recording_marker.hpp>
#include <SushiSYCL/recording_backend/recording_stream.hpp>

namespace SushiSYCL::RecordingBackend
{
    RecordingContext::RecordingContext() noexcept : memory_(recording_), modules_(recording_)
    {
    }

    Result<std::unique_ptr<Runtime::Stream>> RecordingContext::create_stream()
    {
        if (recording_.stream_creation != Status::Ok)
        {
            return recording_.stream_creation;
        }
        return std::unique_ptr<Runtime::Stream>(std::make_unique<RecordingStream>(recording_));
    }

    Result<std::unique_ptr<Runtime::Marker>>
    RecordingContext::create_marker(Runtime::MarkerTiming timing)
    {
        if (recording_.marker_creation != Status::Ok)
        {
            return recording_.marker_creation;
        }
        const std::scoped_lock lock(recording_.writing);
        return std::unique_ptr<Runtime::Marker>(
            std::make_unique<RecordingMarker>(recording_, ++recording_.markers, timing));
    }

    RecordingMemory& RecordingContext::memory() noexcept
    {
        return memory_;
    }

    Runtime::KernelLoader& RecordingContext::kernels() noexcept
    {
        return *kernels_;
    }

    void RecordingContext::load_with(Runtime::KernelLoader& loader) noexcept
    {
        kernels_ = &loader;
    }

    Recording& RecordingContext::recording() noexcept
    {
        return recording_;
    }

    void* RecordingContext::find_capability(std::string_view name) noexcept
    {
        const auto found = capabilities_.find(name);
        return found == capabilities_.end() ? nullptr : found->second;
    }
} // namespace SushiSYCL::RecordingBackend

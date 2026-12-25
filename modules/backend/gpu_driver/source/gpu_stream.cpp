/**************************************************************************/
/* gpu_stream.cpp                                                         */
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
 * @file gpu_stream.cpp
 * @brief Turns the commands of the runtime into calls of a GPU's driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_stream.hpp"

#include "gpu_marker.hpp"

namespace SushiSYCL::GpuBackend
{
    GpuStream::GpuStream(StreamCalls& calls, StreamHandle stream) noexcept
        : calls_(calls), stream_(stream), commands_(calls, stream)
    {
    }

    GpuStream::~GpuStream()
    {
        // The driver logs a failure, and nobody is left to return it to.
        static_cast<void>(calls_.synchronise(stream_));
        calls_.destroy_stream(stream_);
    }

    Status GpuStream::launch(const Runtime::KernelLaunch& launch)
    {
        return commands_.launch(launch);
    }

    Status GpuStream::copy(void* destination, const void* source, std::size_t size)
    {
        return commands_.copy(destination, source, size);
    }

    Status GpuStream::copy_strided(const Runtime::StridedCopy& copy)
    {
        return commands_.copy_strided(copy);
    }

    Status GpuStream::set(void* destination, Runtime::SetPattern pattern, std::size_t count)
    {
        return commands_.set(destination, pattern, count);
    }

    Status GpuStream::wait_for(const Runtime::Marker& marker)
    {
        const Result<const GpuMarker*> own = marker.as_own<GpuMarker>();
        return own ? calls_.wait_for(stream_, own.value()->event()) : own.status();
    }

    Status GpuStream::record(Runtime::Marker& marker)
    {
        const Result<GpuMarker*> own = marker.as_own<GpuMarker>();
        return own ? own.value()->record_on(calls_, stream_) : own.status();
    }

    Status GpuStream::synchronise()
    {
        return calls_.synchronise(stream_);
    }

    StreamHandle GpuStream::handle() const noexcept
    {
        return stream_;
    }

    Result<StreamHandle> driver_stream_of(Runtime::Stream& stream) noexcept
    {
        const Result<GpuStream*> own = stream.as_own<GpuStream>();
        return own ? Result<StreamHandle>(own.value()->handle()) : own.status();
    }
} // namespace SushiSYCL::GpuBackend

/**************************************************************************/
/* gpu_external_semaphores.cpp                                            */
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
 * @file gpu_external_semaphores.cpp
 * @brief Uses semaphores of another interface in the streams of a GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_external_semaphores.hpp"

#include "gpu_stream.hpp"

namespace SushiSYCL::GpuBackend
{
    GpuExternalSemaphores::GpuExternalSemaphores(ExternalSemaphoreCalls& calls) noexcept
        : calls_(calls)
    {
    }

    Result<Runtime::ImportedSemaphore>
    GpuExternalSemaphores::import_semaphore(const Runtime::ExternalSemaphoreRequest& request)
    {
        return calls_.import_semaphore(request);
    }

    Status GpuExternalSemaphores::release(Runtime::ImportedSemaphore semaphore)
    {
        return calls_.release(semaphore);
    }

    Status GpuExternalSemaphores::wait(Runtime::Stream& stream,
                                       Runtime::ImportedSemaphore semaphore, std::uint64_t value)
    {
        const Result<StreamHandle> lane = driver_stream_of(stream);
        return lane ? calls_.wait(lane.value(), semaphore, value) : lane.status();
    }

    Status GpuExternalSemaphores::signal(Runtime::Stream& stream,
                                         Runtime::ImportedSemaphore semaphore, std::uint64_t value)
    {
        const Result<StreamHandle> lane = driver_stream_of(stream);
        return lane ? calls_.signal(lane.value(), semaphore, value) : lane.status();
    }
} // namespace SushiSYCL::GpuBackend

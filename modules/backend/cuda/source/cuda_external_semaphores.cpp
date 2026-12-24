/**************************************************************************/
/* cuda_external_semaphores.cpp                                           */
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
 * @file cuda_external_semaphores.cpp
 * @brief Lets streams of CUDA take turns with the queues of Vulkan.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_external_semaphores.hpp"

#include <utility>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/external_descriptions.hpp>

namespace SushiSYCL::CudaBackend
{
    using GpuBackend::handle_of;
    using GpuBackend::object_of;

    CudaExternalSemaphores::CudaExternalSemaphores(
        std::shared_ptr<const CudaOpenDevice> device) noexcept
        : device_(std::move(device))
    {
    }

    Result<Runtime::ImportedSemaphore>
    CudaExternalSemaphores::import_semaphore(const Runtime::ExternalSemaphoreRequest& request)
    {
        const Result<GpuBackend::SemaphoreHandleDescription> description =
            GpuBackend::describe_semaphore(request);
        if (!description)
        {
            return description.status();
        }
        void* semaphore = nullptr;
        const Status status =
            device_->call("cuImportExternalSemaphore", device_->api().import_external_semaphore,
                          &semaphore, &description.value());
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<Runtime::ImportedSemaphore>(semaphore);
    }

    Status CudaExternalSemaphores::release(Runtime::ImportedSemaphore semaphore)
    {
        return device_->call("cuDestroyExternalSemaphore",
                             device_->api().destroy_external_semaphore,
                             object_of<void*>(semaphore));
    }

    Status CudaExternalSemaphores::wait(GpuBackend::StreamHandle stream,
                                        Runtime::ImportedSemaphore semaphore, std::uint64_t value)
    {
        GpuBackend::SemaphoreUse use;
        use.value = value;
        const GpuBackend::SemaphoreUse* const wanted = &use;
        void* const object = object_of<void*>(semaphore);
        return device_->call("cuWaitExternalSemaphoresAsync",
                             device_->api().wait_external_semaphores, &object, wanted, 1U,
                             object_of<void*>(stream));
    }

    Status CudaExternalSemaphores::signal(GpuBackend::StreamHandle stream,
                                          Runtime::ImportedSemaphore semaphore, std::uint64_t value)
    {
        GpuBackend::SemaphoreUse use;
        use.value = value;
        const GpuBackend::SemaphoreUse* const wanted = &use;
        void* const object = object_of<void*>(semaphore);
        return device_->call("cuSignalExternalSemaphoresAsync",
                             device_->api().signal_external_semaphores, &object, wanted, 1U,
                             object_of<void*>(stream));
    }
} // namespace SushiSYCL::CudaBackend

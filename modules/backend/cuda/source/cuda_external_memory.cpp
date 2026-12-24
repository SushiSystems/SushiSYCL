/**************************************************************************/
/* cuda_external_memory.cpp                                               */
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
 * @file cuda_external_memory.cpp
 * @brief Imports memory of Vulkan into CUDA.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_external_memory.hpp"

#include <cstdint>
#include <utility>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/external_descriptions.hpp>

namespace SushiSYCL::CudaBackend
{
    using GpuBackend::handle_of;
    using GpuBackend::object_of;

    CudaExternalMemory::CudaExternalMemory(std::shared_ptr<const CudaOpenDevice> device) noexcept
        : device_(std::move(device))
    {
    }

    Result<Runtime::ImportedMemory>
    CudaExternalMemory::import_memory(const Runtime::ExternalMemoryRequest& request)
    {
        const Result<GpuBackend::MemoryHandleDescription> description =
            GpuBackend::describe_memory(request);
        if (!description)
        {
            return description.status();
        }
        void* memory = nullptr;
        const Status status =
            device_->call("cuImportExternalMemory", device_->api().import_external_memory, &memory,
                          &description.value());
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<Runtime::ImportedMemory>(memory);
    }

    Result<void*> CudaExternalMemory::map(Runtime::ImportedMemory memory,
                                          const Runtime::MemoryPart& part)
    {
        GpuBackend::MemoryPartDescription description;
        description.offset = part.offset;
        description.size = part.size;
        const GpuBackend::MemoryPartDescription* const wanted = &description;
        CudaAddress address = 0;
        const Status status = device_->call("cuExternalMemoryGetMappedBuffer",
                                            device_->api().external_memory_get_mapped_buffer,
                                            &address, object_of<void*>(memory), wanted);
        if (status != Status::Ok)
        {
            return status;
        }
        return reinterpret_cast<void*>(static_cast<std::uintptr_t>(address));
    }

    Status CudaExternalMemory::unmap(void* address)
    {
        return device_->call("cuMemFree", device_->api().mem_free,
                             static_cast<CudaAddress>(reinterpret_cast<std::uintptr_t>(address)));
    }

    Status CudaExternalMemory::release(Runtime::ImportedMemory memory)
    {
        return device_->call("cuDestroyExternalMemory", device_->api().destroy_external_memory,
                             object_of<void*>(memory));
    }
} // namespace SushiSYCL::CudaBackend

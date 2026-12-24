/**************************************************************************/
/* gpu_external_memory.cpp                                                */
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
 * @file gpu_external_memory.cpp
 * @brief Imports memory of another interface into a GPU's context.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_external_memory.hpp"

namespace SushiSYCL::GpuBackend
{
    GpuExternalMemory::GpuExternalMemory(Runtime::ExternalMemoryCapability& driver,
                                         GpuAllocations& allocations) noexcept
        : driver_(driver), allocations_(allocations)
    {
    }

    Result<Runtime::ImportedMemory>
    GpuExternalMemory::import_memory(const Runtime::ExternalMemoryRequest& request)
    {
        return driver_.import_memory(request);
    }

    Result<void*> GpuExternalMemory::map(Runtime::ImportedMemory memory,
                                         const Runtime::MemoryPart& part)
    {
        const Result<void*> address = driver_.map(memory, part);
        if (!address)
        {
            return address;
        }
        const Status kept = allocations_.keep_mapped(address.value(), part.size);
        if (kept != Status::Ok)
        {
            static_cast<void>(driver_.unmap(address.value()));
            return kept;
        }
        return address;
    }

    Status GpuExternalMemory::unmap(void* address)
    {
        return allocations_.take_mapped(address) ? driver_.unmap(address) : Status::BackendFailure;
    }

    Status GpuExternalMemory::release(Runtime::ImportedMemory memory)
    {
        return driver_.release(memory);
    }
} // namespace SushiSYCL::GpuBackend

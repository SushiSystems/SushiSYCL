/**************************************************************************/
/* gpu_memory.cpp                                                         */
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
 * @file gpu_memory.cpp
 * @brief Allocates USM through the driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_memory.hpp"

namespace SushiSYCL::GpuBackend
{
    GpuMemory::GpuMemory(MemoryCalls& calls, GpuAllocations& allocations) noexcept
        : calls_(calls), allocations_(allocations)
    {
    }

    GpuMemory::~GpuMemory()
    {
        while (const auto left = allocations_.take_any())
        {
            // The driver logs a failure, and nobody is left to return it to.
            static_cast<void>(calls_.release(left->kind, left->block));
        }
    }

    Result<void*> GpuMemory::allocate(Runtime::MemoryKind kind, std::size_t size,
                                      std::size_t alignment)
    {
        const Result<std::size_t> bytes = GpuAllocations::block_size(size, alignment);
        if (!bytes)
        {
            return bytes.status();
        }
        const Result<void*> block = calls_.allocate(kind, bytes.value());
        if (!block)
        {
            return block;
        }
        const Result<void*> pointer = allocations_.keep(kind, block.value(), size, alignment);
        if (!pointer)
        {
            static_cast<void>(calls_.release(kind, block.value()));
        }
        return pointer;
    }

    Status GpuMemory::release(void* pointer)
    {
        const auto allocation = allocations_.take(pointer);
        return allocation ? calls_.release(allocation->kind, allocation->block)
                          : Status::BackendFailure;
    }

    std::optional<Runtime::PointerInfo> GpuMemory::describe(const void* pointer) const
    {
        return allocations_.find(pointer);
    }
} // namespace SushiSYCL::GpuBackend

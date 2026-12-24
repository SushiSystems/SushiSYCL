/**************************************************************************/
/* gpu_allocations.cpp                                                    */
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
 * @file gpu_allocations.cpp
 * @brief Aligns and remembers the blocks of a GPU's driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_allocations.hpp"

#include <algorithm>
#include <cstdint>
#include <new>

#include <SushiSYCL/gpu_driver/memory_calls.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "gpu_driver_log_category.hpp"

namespace SushiSYCL::GpuBackend
{
    Result<std::size_t> GpuAllocations::block_size(std::size_t size, std::size_t alignment)
    {
        const std::size_t padding =
            alignment > MemoryCalls::K_ALIGNMENT ? alignment - MemoryCalls::K_ALIGNMENT : 0;
        // A size of 0 still gets a pointer of its own.
        const std::size_t used = std::max<std::size_t>(size, 1);
        if (used > SIZE_MAX - padding)
        {
            SY_LOG_ERROR(
                K_GPU_DRIVER_LOG_CATEGORY,
                "{} bytes aligned to {} are more than any allocation holds; the allocation fails",
                size, alignment);
            return Status::OutOfDeviceMemory;
        }
        return used + padding;
    }

    Result<void*> GpuAllocations::keep(Runtime::MemoryKind kind, void* block, std::size_t size,
                                       std::size_t alignment)
    {
        const std::uintptr_t step = std::max<std::size_t>(alignment, 1);
        const auto address = reinterpret_cast<std::uintptr_t>(block);
        void* const pointer = static_cast<std::byte*>(block) + (step - address % step) % step;
        try
        {
            table_.add(pointer, {block, size, kind});
            return pointer;
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_ERROR(K_GPU_DRIVER_LOG_CATEGORY,
                         "no host memory to remember {} bytes; the allocation fails", size);
            return Status::OutOfHostMemory;
        }
    }

    std::optional<GpuAllocations::Entry> GpuAllocations::take(const void* pointer)
    {
        std::optional<Entry> entry = table_.take(pointer);
        if (!entry)
        {
            SY_LOG_ERROR(K_GPU_DRIVER_LOG_CATEGORY,
                         "{} is not the start of a USM allocation of this device; nothing is freed",
                         pointer);
        }
        return entry;
    }

    std::optional<GpuAllocations::Entry> GpuAllocations::take_any()
    {
        return table_.take_any();
    }

    Status GpuAllocations::keep_mapped(void* address, std::size_t size)
    {
        try
        {
            mapped_.add(address, {address, size, Runtime::MemoryKind::Device});
            return Status::Ok;
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_ERROR(K_GPU_DRIVER_LOG_CATEGORY,
                         "no host memory to remember {} mapped bytes; the mapping fails", size);
            return Status::OutOfHostMemory;
        }
    }

    bool GpuAllocations::take_mapped(const void* address)
    {
        const bool is_mapped = mapped_.take(address).has_value();
        if (!is_mapped)
        {
            SY_LOG_ERROR(K_GPU_DRIVER_LOG_CATEGORY,
                         "no memory of another interface is mapped at {}; nothing is unmapped",
                         address);
        }
        return is_mapped;
    }

    std::optional<Runtime::PointerInfo> GpuAllocations::find(const void* pointer) const
    {
        const std::optional<Runtime::PointerInfo> own = table_.find(pointer);
        return own ? own : mapped_.find(pointer);
    }
} // namespace SushiSYCL::GpuBackend

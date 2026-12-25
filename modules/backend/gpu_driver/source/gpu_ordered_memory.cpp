/**************************************************************************/
/* gpu_ordered_memory.cpp                                                 */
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
 * @file gpu_ordered_memory.cpp
 * @brief Allocates and frees memory on a stream of the driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_ordered_memory.hpp"

#include "gpu_stream.hpp"

namespace SushiSYCL::GpuBackend
{
    GpuOrderedMemory::GpuOrderedMemory(OrderedMemoryCalls& calls,
                                       GpuAllocations& allocations) noexcept
        : calls_(calls), allocations_(allocations)
    {
    }

    Result<void*> GpuOrderedMemory::allocate(Runtime::Stream& stream, std::size_t size,
                                             std::size_t alignment)
    {
        const Result<std::size_t> bytes = GpuAllocations::block_size(size, alignment);
        if (!bytes)
        {
            return bytes.status();
        }
        const Result<StreamHandle> lane = driver_stream_of(stream);
        if (!lane)
        {
            return lane.status();
        }
        const Result<void*> block = calls_.allocate(lane.value(), bytes.value());
        if (!block)
        {
            return block;
        }
        const Result<void*> pointer =
            allocations_.keep(Runtime::MemoryKind::Device, block.value(), size, alignment);
        if (!pointer)
        {
            static_cast<void>(calls_.release(lane.value(), block.value()));
        }
        return pointer;
    }

    Status GpuOrderedMemory::release(Runtime::Stream& stream, void* pointer)
    {
        const Result<StreamHandle> lane = driver_stream_of(stream);
        if (!lane)
        {
            return lane.status();
        }
        const auto allocation = allocations_.take(pointer);
        return allocation ? calls_.release(lane.value(), allocation->block)
                          : Status::BackendFailure;
    }
} // namespace SushiSYCL::GpuBackend

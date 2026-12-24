/**************************************************************************/
/* host_memory.cpp                                                        */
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
 * @file host_memory.cpp
 * @brief Defines the host device's USM over the aligned operator new.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_memory.hpp"

#include <algorithm>
#include <new>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "host_log_category.hpp"

namespace SushiSYCL::HostBackend
{
    HostMemory::HostMemory(std::uint64_t largest_allocation) noexcept
        : largest_allocation_(largest_allocation)
    {
    }

    void HostMemory::AlignedDelete::operator()(void* memory) const noexcept
    {
        ::operator delete(memory, std::align_val_t{alignment});
    }

    Result<void*> HostMemory::allocate(Runtime::MemoryKind kind, std::size_t size,
                                       std::size_t alignment)
    {
        if (size > largest_allocation_)
        {
            SY_LOG_ERROR(K_HOST_LOG_CATEGORY,
                         "{} bytes are more than the {} the host device allocates at once; the "
                         "allocation fails",
                         size, largest_allocation_);
            return Status::OutOfHostMemory;
        }
        const std::size_t used_alignment = std::max(alignment, K_MINIMUM_ALIGNMENT);
        try
        {
            // A size of 0 still gets a pointer of its own.
            Block memory(
                ::operator new(std::max<std::size_t>(size, 1), std::align_val_t{used_alignment}),
                AlignedDelete{used_alignment});
            void* const pointer = memory.get();
            allocations_.add(pointer, {std::move(memory), size, kind});
            return pointer;
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_ERROR(K_HOST_LOG_CATEGORY,
                         "no host memory for {} bytes aligned to {}; the allocation fails", size,
                         used_alignment);
            return Status::OutOfHostMemory;
        }
    }

    Status HostMemory::release(void* pointer)
    {
        if (!allocations_.take(pointer))
        {
            SY_LOG_ERROR(K_HOST_LOG_CATEGORY,
                         "{} is not the start of a USM allocation of the host device; nothing is "
                         "freed",
                         static_cast<const void*>(pointer));
            return Status::BackendFailure;
        }
        return Status::Ok;
    }

    std::optional<Runtime::PointerInfo> HostMemory::describe(const void* pointer) const
    {
        return allocations_.find(pointer);
    }
} // namespace SushiSYCL::HostBackend

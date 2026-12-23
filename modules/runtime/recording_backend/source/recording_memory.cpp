/**************************************************************************/
/* recording_memory.cpp                                                   */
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
 * @file recording_memory.cpp
 * @brief Implements the memory that runs out when its recording says so.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_memory.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>

namespace SushiSYCL::RecordingBackend
{
    RecordingMemory::RecordingMemory(const Recording& recording) noexcept : recording_(recording)
    {
    }

    Result<void*> RecordingMemory::allocate(Runtime::MemoryKind kind, std::size_t size,
                                            std::size_t alignment)
    {
        const std::scoped_lock lock(mutex_);
        if (allocations_.size() >= recording_.most_allocations)
        {
            return Status::OutOfDeviceMemory;
        }
        const std::size_t boundary = std::max(alignment, alignof(std::max_align_t));
        std::size_t space = size + boundary;
        auto room = std::make_unique<std::byte[]>(space);
        void* first = room.get();
        std::align(boundary, size, first, space);
        allocations_.push_back({std::move(room), static_cast<std::byte*>(first), size, kind});
        return first;
    }

    Status RecordingMemory::release(void* pointer)
    {
        const std::scoped_lock lock(mutex_);
        const std::size_t released = std::erase_if(allocations_,
                                                   [pointer](const Allocation& allocation)
                                                   {
                                                       return allocation.bytes == pointer;
                                                   });
        return released == 1 ? Status::Ok : Status::BackendFailure;
    }

    std::optional<Runtime::PointerInfo> RecordingMemory::describe(const void* pointer) const
    {
        const auto* const byte = static_cast<const std::byte*>(pointer);
        const auto holds = [byte](const Allocation& allocation)
        {
            return std::greater_equal<>{}(byte, allocation.bytes) &&
                   std::less<>{}(byte, allocation.bytes + allocation.size);
        };
        const std::scoped_lock lock(mutex_);
        const auto found = std::ranges::find_if(allocations_, holds);
        if (found == allocations_.end())
        {
            return std::nullopt;
        }
        return Runtime::PointerInfo{found->kind, found->bytes, found->size};
    }

    std::size_t RecordingMemory::live() const noexcept
    {
        const std::scoped_lock lock(mutex_);
        return allocations_.size();
    }
} // namespace SushiSYCL::RecordingBackend

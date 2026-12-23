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
#include <functional>
#include <utility>

namespace SushiSYCL::RecordingBackend
{
    RecordingMemory::RecordingMemory(const Recording& recording) noexcept : recording_(recording)
    {
    }

    Result<void*> RecordingMemory::allocate(Runtime::MemoryKind kind, std::size_t size,
                                            std::size_t /*alignment*/)
    {
        if (allocations_.size() >= recording_.most_allocations)
        {
            return Status::OutOfDeviceMemory;
        }
        auto bytes = std::make_unique<std::byte[]>(size);
        void* const pointer = bytes.get();
        allocations_.push_back({std::move(bytes), size, kind});
        return pointer;
    }

    Status RecordingMemory::release(void* pointer)
    {
        const std::size_t released = std::erase_if(allocations_,
                                                   [pointer](const Allocation& allocation)
                                                   {
                                                       return allocation.bytes.get() == pointer;
                                                   });
        return released == 1 ? Status::Ok : Status::BackendFailure;
    }

    std::optional<Runtime::PointerInfo> RecordingMemory::describe(const void* pointer) const
    {
        const auto* const byte = static_cast<const std::byte*>(pointer);
        const auto holds = [byte](const Allocation& allocation)
        {
            const std::byte* const first = allocation.bytes.get();
            return std::greater_equal<>{}(byte, first) &&
                   std::less<>{}(byte, first + allocation.size);
        };
        const auto found = std::ranges::find_if(allocations_, holds);
        if (found == allocations_.end())
        {
            return std::nullopt;
        }
        return Runtime::PointerInfo{found->kind, found->bytes.get(), found->size};
    }

    std::size_t RecordingMemory::live() const noexcept
    {
        return allocations_.size();
    }
} // namespace SushiSYCL::RecordingBackend

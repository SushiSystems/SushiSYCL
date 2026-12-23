/**************************************************************************/
/* counted_memory.hpp                                                     */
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
 * @file counted_memory.hpp
 * @brief Allocates the host's copy of a buffer and counts what happens to it.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#pragma once

#include <atomic>
#include <cstddef>
#include <new>

#include <SushiSYCL/buffer_requests/buffer_request.hpp>
#include <SushiSYCL/status/status.hpp>

/// @brief Counts the allocations and the end of one or more buffers, which it outlives.
struct MemoryCounts
{
        std::atomic<int> allocated = 0; /**< Counts the copies the host has got. */
        std::atomic<int> destroyed = 0; /**< Counts the buffers that let go of theirs. */
};

/// @brief Is what a buffer owns to allocate its copy on the host.
class CountedMemory final
{
    public:
        /// @brief Returns the request for a buffer of @p size bytes that counts in @p counts.
        static SushiSYCL::Api::BufferRequest request_for(MemoryCounts& counts, std::size_t size)
        {
            SushiSYCL::Api::BufferRequest request;
            request.size = size;
            request.alignment = alignof(std::max_align_t);
            request.host_memory = {new CountedMemory(counts, size), &CountedMemory::allocate,
                                   &CountedMemory::destroy};
            return request;
        }

    private:
        CountedMemory(MemoryCounts& counts, std::size_t size) noexcept
            : counts_(counts), size_(size)
        {
        }

        /// @brief Allocates the copy of the buffer that owns @p data.
        static SushiSYCL::Status allocate(void* data, void*& memory) noexcept
        {
            auto& self = *static_cast<CountedMemory*>(data);
            self.memory_ = ::operator new(self.size_, std::nothrow);
            memory = self.memory_;
            ++self.counts_.allocated;
            return memory == nullptr ? SushiSYCL::Status::OutOfHostMemory : SushiSYCL::Status::Ok;
        }

        /// @brief Frees the copy and @p data itself.
        static void destroy(void* data) noexcept
        {
            auto* const self = static_cast<CountedMemory*>(data);
            ++self->counts_.destroyed;
            ::operator delete(self->memory_);
            delete self;
        }

        MemoryCounts& counts_;
        std::size_t size_;
        void* memory_ = nullptr;
};

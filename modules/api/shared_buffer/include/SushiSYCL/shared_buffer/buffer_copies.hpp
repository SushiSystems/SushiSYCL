/**************************************************************************/
/* buffer_copies.hpp                                                      */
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
 * @file buffer_copies.hpp
 * @brief Owns the copies of a buffer, one per memory.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <cstddef>
#include <vector>

#include <SushiSYCL/buffer_requests/buffer_request.hpp>
#include <SushiSYCL/shared_buffer/memory_id.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

namespace SushiSYCL::Api
{
    struct QueueDevice;

    /// @brief Owns at most one copy of a buffer per memory; its buffer's lock guards it.
    class BufferCopies final
    {
        public:
            /// @brief Holds the memory @p request brings, but not yet its callbacks.
            explicit BufferCopies(const BufferRequest& request) noexcept;

            BufferCopies(const BufferCopies&) = delete;
            BufferCopies& operator=(const BufferCopies&) = delete;
            BufferCopies(BufferCopies&&) = delete;
            BufferCopies& operator=(BufferCopies&&) = delete;

            /// @brief Frees the copies, except for memory of the program.
            /// @pre Nobody uses them any more.
            ~BufferCopies();

            /// @brief Takes over @p host_memory, which allocates the host's copy.
            void take_over(const HostMemoryCallbacks& host_memory) noexcept;

            /// @brief Returns the memory in which @p device, or the host for null, uses the buffer.
            [[nodiscard]] MemoryId memory_of(const QueueDevice* device);

            /// @brief Returns the copy in @p memory and allocates it when there is none.
            [[nodiscard]] Result<void*> place(MemoryId memory);

            /// @brief Returns the copy in @p memory, or null when there is none.
            [[nodiscard]] const void* find(MemoryId memory) const noexcept;

        private:
            /// @brief Holds the copy on one device.
            struct DeviceCopy
            {
                    Runtime::UsmHeap* heap;  /**< Allocates memory of the device. */
                    void* address = nullptr; /**< Points to the copy, or is null. */
            };

            std::size_t size_;
            std::size_t alignment_;
            HostMemoryCallbacks host_memory_;
            void* host_;
            const void* read_only_;
            // The first one has the number `K_FIRST_DEVICE_MEMORY`.
            std::vector<DeviceCopy> devices_;
    };
} // namespace SushiSYCL::Api

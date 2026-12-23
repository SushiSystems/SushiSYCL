/**************************************************************************/
/* usm_heap.hpp                                                           */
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
 * @file usm_heap.hpp
 * @brief Declares the allocator of unified shared memory of one context.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#pragma once

#include <cstddef>
#include <mutex>
#include <optional>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/mark.hpp>
#include <SushiSYCL/usm/ordered_memory.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Allocates and frees unified shared memory, at once or in the order of a queue.
     *
     * Any thread may call it; a call that takes a queue counts as a call of that queue.
     */
    class UsmHeap final
    {
        public:
            /// @brief Allocates in @p context, which outlives the heap.
            explicit UsmHeap(Context& context) noexcept;

            UsmHeap(const UsmHeap&) = delete;
            UsmHeap& operator=(const UsmHeap&) = delete;
            UsmHeap(UsmHeap&&) = delete;
            UsmHeap& operator=(UsmHeap&&) = delete;

            /// @brief Waits for the frees that are still to come.
            ~UsmHeap();

            /**
             * @brief Allocates @p size bytes that any queue of the context may use at once.
             *
             * @pre @p alignment is a power of two, or 0 for the backend's own choice.
             */
            [[nodiscard]] Result<void*> allocate(MemoryKind kind, std::size_t size,
                                                 std::size_t alignment);

            /// @brief Frees @p pointer at once; null is allowed and does nothing.
            /// @pre No command issued so far still uses it, and `allocate` returned it.
            Status release(void* pointer);

            /**
             * @brief Allocates as a command of @p queue, for the commands that follow in it.
             *
             * A failure becomes the queue's failure, and a queue that has failed allocates nothing.
             */
            [[nodiscard]] Result<void*> allocate_on(InOrderQueue& queue, MemoryKind kind,
                                                    std::size_t size, std::size_t alignment);

            /// @brief Frees @p pointer behind the commands of @p queue so far; null does nothing.
            /// @pre `allocate_on` returned it for the same @p kind.
            Status release_on(InOrderQueue& queue, MemoryKind kind, void* pointer);

            /// @brief Returns the allocation @p pointer points into, or nothing outside every one.
            [[nodiscard]] std::optional<PointerInfo> describe(const void* pointer) const;

            /// @brief Frees what the queues have left behind since the last call.
            void collect() noexcept;

        private:
            /// @brief Holds memory that is freed once the mark is reached.
            struct DeferredFree
            {
                    void* pointer; /**< Points to the allocation. */
                    Mark mark;     /**< Marks the last command that may use it. */
            };

            /// @brief Frees @p pointer once @p queue has reached the commands it has now.
            /// @return False when that cannot be noted down.
            [[nodiscard]] bool defer(InOrderQueue& queue, void* pointer);

            /// @brief Waits for the deferred frees the device has and carries them out.
            /// @return Whether there was one.
            bool collect_all() noexcept;

            Context& context_;
            OrderedMemoryCapability* ordered_;
            std::mutex deferred_mutex_;
            std::vector<DeferredFree> deferred_;
    };
} // namespace SushiSYCL::Runtime

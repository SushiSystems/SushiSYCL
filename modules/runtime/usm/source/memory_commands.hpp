/**************************************************************************/
/* memory_commands.hpp                                                    */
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
 * @file memory_commands.hpp
 * @brief Declares the commands that allocate and free in a queue's order.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/usm/ordered_memory.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Allocates in the stream's order.
    struct OrderedAllocation
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            OrderedMemoryCapability& memory; /**< Allocates. */
            std::size_t size;                /**< Counts the bytes. */
            std::size_t alignment;           /**< Aligns the first byte. */
            void*& pointer;                  /**< Takes the allocation. */

            /// @brief Allocates on @p stream.
            Status run(Stream& stream) const
            {
                const Result<void*> allocated = memory.allocate(stream, size, alignment);
                pointer = allocated ? allocated.value() : nullptr;
                return allocated.status();
            }
    };

    /// @brief Allocates at once, in the place of the stream's own allocation.
    struct ImmediateAllocation
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            UsmHeap& heap;         /**< Allocates. */
            MemoryKind kind;       /**< Says who reaches the memory. */
            std::size_t size;      /**< Counts the bytes. */
            std::size_t alignment; /**< Aligns the first byte. */
            void*& pointer;        /**< Takes the allocation. */

            /// @brief Allocates without a command for the stream.
            Status run(Stream& /*stream*/) const
            {
                const Result<void*> allocated = heap.allocate(kind, size, alignment);
                pointer = allocated ? allocated.value() : nullptr;
                return allocated.status();
            }
    };

    /// @brief Frees in the stream's order, also after a failure.
    struct OrderedRelease
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = true;

            OrderedMemoryCapability& memory; /**< Frees. */
            void* pointer;                   /**< Points to the allocation. */

            /// @brief Frees on @p stream.
            Status run(Stream& stream) const
            {
                return memory.release(stream, pointer);
            }

            /// @brief Returns the free itself.
            [[nodiscard]] OrderedRelease held() const noexcept
            {
                return *this;
            }
    };
} // namespace SushiSYCL::Runtime

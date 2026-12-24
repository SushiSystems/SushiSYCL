/**************************************************************************/
/* gpu_allocations.hpp                                                    */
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
 * @file gpu_allocations.hpp
 * @brief Declares the record of what a GPU's driver allocated for a context.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <optional>

#include <SushiSYCL/allocation_table/allocation_table.hpp>
#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Aligns the blocks of the driver and remembers them; any thread may call it.
    class GpuAllocations final
    {
        public:
            /// @brief Holds an allocation with the block the driver gave for it.
            using Entry = Runtime::AllocationTable<void*>::Entry;

            /// @brief Returns how large a block holds @p size bytes at @p alignment, or
            /// `Status::OutOfDeviceMemory` when no block can be that large.
            [[nodiscard]] static Result<std::size_t> block_size(std::size_t size,
                                                                std::size_t alignment);

            /**
             * @brief Remembers @p block and returns the aligned address in it.
             *
             * @pre @p block has the size block_size() returned.
             * @return `Status::OutOfHostMemory` when it cannot; the caller then frees the block.
             */
            [[nodiscard]] Result<void*> keep(Runtime::MemoryKind kind, void* block,
                                             std::size_t size, std::size_t alignment);

            /// @brief Takes out what starts at @p pointer, or logs that nothing does.
            [[nodiscard]] std::optional<Entry> take(const void* pointer);

            /// @brief Takes any one allocation out, or returns nothing when none is left.
            [[nodiscard]] std::optional<Entry> take_any();

            /// @brief Returns the allocation @p pointer points into, or nothing outside every one.
            [[nodiscard]] std::optional<Runtime::PointerInfo> find(const void* pointer) const;

        private:
            Runtime::AllocationTable<void*> table_;
    };
} // namespace SushiSYCL::GpuBackend

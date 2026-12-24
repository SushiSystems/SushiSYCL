/**************************************************************************/
/* gpu_ordered_memory.hpp                                                 */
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
 * @file gpu_ordered_memory.hpp
 * @brief Declares the memory a GPU allocates as a command of a stream.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/gpu_driver/ordered_memory_calls.hpp>
#include <SushiSYCL/usm/ordered_memory.hpp>

#include "gpu_allocations.hpp"

namespace SushiSYCL::GpuBackend
{
    /// @brief Allocates and frees device memory in the order of a stream's commands.
    class GpuOrderedMemory final : public Runtime::OrderedMemoryCapability
    {
        public:
            /// @brief Allocates through @p calls and keeps the allocations in @p allocations.
            GpuOrderedMemory(OrderedMemoryCalls& calls, GpuAllocations& allocations) noexcept;

            [[nodiscard]] Result<void*> allocate(Runtime::Stream& stream, std::size_t size,
                                                 std::size_t alignment) override;
            Status release(Runtime::Stream& stream, void* pointer) override;

        private:
            OrderedMemoryCalls& calls_;
            GpuAllocations& allocations_;
    };
} // namespace SushiSYCL::GpuBackend

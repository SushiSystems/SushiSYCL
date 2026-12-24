/**************************************************************************/
/* gpu_memory.hpp                                                         */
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
 * @file gpu_memory.hpp
 * @brief Declares the USM of a GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <optional>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/gpu_driver/memory_calls.hpp>

#include "gpu_allocations.hpp"

namespace SushiSYCL::GpuBackend
{
    /// @brief Allocates the three kinds of USM; what is left at its end is freed.
    class GpuMemory final : public Runtime::Memory
    {
        public:
            /// @brief Allocates through @p calls and keeps the allocations in @p allocations.
            GpuMemory(MemoryCalls& calls, GpuAllocations& allocations) noexcept;
            GpuMemory(const GpuMemory&) = delete;
            GpuMemory& operator=(const GpuMemory&) = delete;
            GpuMemory(GpuMemory&&) = delete;
            GpuMemory& operator=(GpuMemory&&) = delete;
            ~GpuMemory() override;

            [[nodiscard]] Result<void*> allocate(Runtime::MemoryKind kind, std::size_t size,
                                                 std::size_t alignment) override;
            Status release(void* pointer) override;
            [[nodiscard]] std::optional<Runtime::PointerInfo>
            describe(const void* pointer) const override;

        private:
            MemoryCalls& calls_;
            GpuAllocations& allocations_;
    };
} // namespace SushiSYCL::GpuBackend

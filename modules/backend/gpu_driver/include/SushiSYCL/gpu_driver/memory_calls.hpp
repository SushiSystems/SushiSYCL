/**************************************************************************/
/* memory_calls.hpp                                                       */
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
 * @file memory_calls.hpp
 * @brief Declares the calls of a GPU's driver that allocate memory.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /**
     * @brief Allocates memory of one device; any thread may call it.
     *
     * Every size is more than 0. A failure is logged with the driver's reason.
     */
    class MemoryCalls
    {
        public:
            /// @brief Holds an alignment every allocation of either driver has.
            static constexpr std::size_t K_ALIGNMENT = 64;

            virtual ~MemoryCalls() = default;

            /// @brief Allocates @p size bytes of @p kind.
            [[nodiscard]] virtual Result<void*> allocate(Runtime::MemoryKind kind,
                                                         std::size_t size) = 0;

            /// @brief Frees @p block, an allocation of @p kind.
            virtual Status release(Runtime::MemoryKind kind, void* block) = 0;

            /// @brief Returns whether the device allocates as a command of a stream.
            [[nodiscard]] virtual bool has_ordered_memory() const noexcept = 0;

            /// @brief Allocates @p size bytes for the commands that follow in @p stream.
            /// @pre has_ordered_memory()
            [[nodiscard]] virtual Result<void*> allocate_ordered(StreamHandle stream,
                                                                 std::size_t size) = 0;

            /// @brief Frees @p block of allocate_ordered() behind the commands of @p stream.
            virtual Status release_ordered(StreamHandle stream, void* block) = 0;
    };
} // namespace SushiSYCL::GpuBackend

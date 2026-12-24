/**************************************************************************/
/* ordered_memory_calls.hpp                                               */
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
 * @file ordered_memory_calls.hpp
 * @brief Declares the calls of a GPU's driver that allocate as commands of a stream.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /**
     * @brief Allocates device memory in the order of a stream's commands; any thread may call it.
     *
     * Every size is more than 0 and every block is aligned to `MemoryCalls::K_ALIGNMENT`.
     */
    class OrderedMemoryCalls
    {
        public:
            virtual ~OrderedMemoryCalls() = default;

            /// @brief Allocates @p size bytes for the commands that follow in @p stream.
            [[nodiscard]] virtual Result<void*> allocate(StreamHandle stream,
                                                         std::size_t size) = 0;

            /// @brief Frees @p block of allocate() behind the commands of @p stream.
            virtual Status release(StreamHandle stream, void* block) = 0;
    };
} // namespace SushiSYCL::GpuBackend

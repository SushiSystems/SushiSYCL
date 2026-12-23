/**************************************************************************/
/* memory.hpp                                                             */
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
 * @file memory.hpp
 * @brief Declares the allocation of memory kernels reach through pointers.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Says who reaches an allocation and where it lives.
    enum class MemoryKind : std::uint8_t
    {
        Device, /**< It lives on the device, and only the device reaches it. */
        Host,   /**< It lives on the host, and the device reaches it there. */
        Shared, /**< It moves between the two, and both reach it. */
    };

    /// @brief Describes the allocation a pointer points into.
    struct PointerInfo
    {
            MemoryKind kind;  /**< Says who reaches it. */
            const void* base; /**< Points to its first byte. */
            std::size_t size; /**< Counts its bytes. */
    };

    /// @brief Allocates and frees USM; any thread may call it.
    class Memory
    {
        public:
            virtual ~Memory() = default;

            /**
             * @brief Allocates @p size bytes aligned to @p alignment.
             *
             * @pre @p alignment is a power of two, or 0 for the backend's own choice.
             * @return A pointer that is not null, also for a size of 0.
             */
            [[nodiscard]] virtual Result<void*> allocate(MemoryKind kind, std::size_t size,
                                                         std::size_t alignment) = 0;

            /// @brief Frees the allocation that starts at @p pointer.
            /// @pre No command given to a stream still uses it.
            virtual Status release(void* pointer) = 0;

            /// @brief Returns the allocation @p pointer points into, or nothing outside every one.
            [[nodiscard]] virtual std::optional<PointerInfo>
            describe(const void* pointer) const = 0;
    };
} // namespace SushiSYCL::Runtime

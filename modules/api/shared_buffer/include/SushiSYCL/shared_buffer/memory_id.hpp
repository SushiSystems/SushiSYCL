/**************************************************************************/
/* memory_id.hpp                                                          */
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
 * @file memory_id.hpp
 * @brief Numbers the memories that hold copies of a buffer.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::Api
{
    /// @brief Numbers a memory that may hold a copy of a buffer. Of two that hold the data, the
    /// lower number is the cheaper one to copy from.
    using MemoryId = std::uint32_t;

    /// @brief Is the memory of the host.
    inline constexpr MemoryId K_HOST_MEMORY = 0;

    /// @brief Is memory of the program that nobody writes.
    inline constexpr MemoryId K_READ_ONLY_MEMORY = 1;

    /// @brief Is the memory of the first device that uses the buffer; other devices follow.
    inline constexpr MemoryId K_FIRST_DEVICE_MEMORY = 2;

    /// @brief Returns whether @p memory belongs to a device.
    [[nodiscard]] constexpr bool is_device_memory(MemoryId memory) noexcept
    {
        return memory >= K_FIRST_DEVICE_MEMORY;
    }
} // namespace SushiSYCL::Api

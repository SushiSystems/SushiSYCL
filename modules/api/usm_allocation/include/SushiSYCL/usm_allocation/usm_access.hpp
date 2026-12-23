/**************************************************************************/
/* usm_access.hpp                                                         */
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
 * @file usm_access.hpp
 * @brief Declares the library functions that allocate, free and look up USM.
 * @author Mustafa Garip
 * @see modules/api/usm_allocation/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says who reaches an allocation and where it lives.
    enum class AllocationKind : std::uint32_t
    {
        Device, /**< It lives on the device, and only the device reaches it. */
        Host,   /**< It lives on the host, and the device reaches it there. */
        Shared, /**< It moves between the two, and both reach it. */
    };

    /**
     * @brief Allocates @p size bytes for the queues of @p device.
     *
     * @param alignment A power of two, or 0 for the backend's own choice.
     */
    [[nodiscard]] SUSHISYCL_API Status allocate_usm(DeviceHandle device, AllocationKind kind,
                                                    std::size_t size, std::size_t alignment,
                                                    void*& pointer) noexcept;

    /// @brief Frees the allocation of @p device that starts at @p pointer.
    /// @pre No command uses it any more.
    [[nodiscard]] SUSHISYCL_API Status free_usm(DeviceHandle device, void* pointer) noexcept;

    /// @brief Looks for the allocation of @p device that @p pointer points into.
    /// @param kind Gets its kind when there is one.
    [[nodiscard]] SUSHISYCL_API Status find_usm(DeviceHandle device, const void* pointer,
                                                bool& is_found, AllocationKind& kind) noexcept;
} // namespace SushiSYCL::Api

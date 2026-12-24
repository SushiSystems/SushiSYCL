/**************************************************************************/
/* resource_access.hpp                                                    */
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
 * @file resource_access.hpp
 * @brief Declares the functions of the library that import memory and semaphores.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/imported_resources/resource_request.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /// @brief Imports the memory of @p size bytes @p request names, or returns
    /// `Status::Unsupported` for a kind @p device does not take.
    [[nodiscard]] SUSHISYCL_API Status import_memory(DeviceHandle device,
                                                     const ResourceRequest& request,
                                                     std::size_t size,
                                                     std::uintptr_t& memory) noexcept;

    /// @brief Gives @p size bytes behind the first @p offset of @p memory an address.
    [[nodiscard]] SUSHISYCL_API Status map_memory(DeviceHandle device, std::uintptr_t memory,
                                                  std::size_t offset, std::size_t size,
                                                  void*& address) noexcept;

    /// @brief Ends the mapping at @p address.
    [[nodiscard]] SUSHISYCL_API Status unmap_memory(DeviceHandle device, void* address) noexcept;

    /// @brief Gives @p memory back.
    [[nodiscard]] SUSHISYCL_API Status release_memory(DeviceHandle device,
                                                      std::uintptr_t memory) noexcept;

    /// @brief Imports the semaphore @p request names, or returns `Status::Unsupported` for a kind
    /// @p device does not take.
    [[nodiscard]] SUSHISYCL_API Status import_semaphore(DeviceHandle device,
                                                        const ResourceRequest& request,
                                                        std::uintptr_t& semaphore) noexcept;

    /// @brief Gives @p semaphore back.
    [[nodiscard]] SUSHISYCL_API Status release_semaphore(DeviceHandle device,
                                                         std::uintptr_t semaphore) noexcept;
} // namespace SushiSYCL::Api

/**************************************************************************/
/* peer_memory_access.hpp                                                 */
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
 * @file peer_memory_access.hpp
 * @brief Declares the functions of the library that open the memory of one device to another.
 * @author Mustafa Garip
 * @see modules/extension/peer_memory/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /// @brief Finds out whether @p device can do the use numbered @p use in the USM of @p peer; no
    /// device is its own peer or one of another backend.
    [[nodiscard]] SUSHISYCL_API Status can_reach_peer(DeviceHandle device, DeviceHandle peer,
                                                      std::uint32_t use, bool& answer) noexcept;

    /// @brief Opens the USM of @p peer to @p device, or returns `Status::Unsupported`.
    /// @param has_changed Gets whether it was closed.
    [[nodiscard]] SUSHISYCL_API Status open_peer(DeviceHandle device, DeviceHandle peer,
                                                 bool& has_changed) noexcept;

    /// @brief Closes the USM of @p peer to @p device.
    /// @param has_changed Gets whether it was open.
    [[nodiscard]] SUSHISYCL_API Status close_peer(DeviceHandle device, DeviceHandle peer,
                                                  bool& has_changed) noexcept;
} // namespace SushiSYCL::Api

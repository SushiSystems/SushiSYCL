/**************************************************************************/
/* architecture_query.hpp                                                 */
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
 * @file architecture_query.hpp
 * @brief Declares the question for the architecture of a device.
 * @author Mustafa Garip
 * @see modules/runtime/device_architecture/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks for the number `architecture_number` gives the device's architecture, or 0 for
    /// one the backend cannot name.
    inline constexpr DeviceQuery<std::uint64_t> K_DEVICE_ARCHITECTURE{"device_architecture"};
} // namespace SushiSYCL::Runtime

/**************************************************************************/
/* plugin_entry.hpp                                                       */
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
 * @file plugin_entry.hpp
 * @brief Declares the one function a plugin exports.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/backend_interface/backend.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Holds the version of the interfaces in this module; every change to one raises it.
    inline constexpr std::uint32_t K_PLUGIN_ABI_VERSION = 2;

    /// @brief Holds the name of the function a plugin exports.
    inline constexpr const char* K_PLUGIN_ENTRY_NAME = "sushisycl_backend_entry";

    /**
     * @brief Returns the version the plugin was built for and hands over its backend.
     *
     * `backend` receives a new object the caller deletes, or null when `abi_version` is another
     * version than the plugin's or when there is no memory for it.
     */
    using PluginEntry = std::uint32_t (*)(std::uint32_t abi_version, Backend** backend);
} // namespace SushiSYCL::Runtime

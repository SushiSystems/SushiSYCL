/**************************************************************************/
/* plugin_entry.cpp                                                       */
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
 * @file plugin_entry.cpp
 * @brief Exports the function through which the runtime takes the Level Zero backend.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include <cstdint>
#include <new>
#include <type_traits>

#include <SushiSYCL/backend_interface/plugin_entry.hpp>
#include <SushiSYCL/level_zero/level_zero_backend.hpp>
#include <SushiSYCL/level_zero/level_zero_library.hpp>
#include <SushiSYCL/version/export.hpp>

/// @brief Hands over a backend for the Intel GPUs of this machine, as `PluginEntry` says.
extern "C" SUSHISYCL_API std::uint32_t
sushisycl_backend_entry(std::uint32_t abi_version, SushiSYCL::Runtime::Backend** backend)
{
    *backend = nullptr;
    if (abi_version != SushiSYCL::Runtime::K_PLUGIN_ABI_VERSION)
    {
        return SushiSYCL::Runtime::K_PLUGIN_ABI_VERSION;
    }
    try
    {
        *backend = new SushiSYCL::LevelZeroBackend::LevelZeroBackend(
            SushiSYCL::LevelZeroBackend::load_level_zero_api);
    }
    catch (const std::bad_alloc&)
    {
        *backend = nullptr;
    }
    return SushiSYCL::Runtime::K_PLUGIN_ABI_VERSION;
}

static_assert(std::is_same_v<decltype(&sushisycl_backend_entry), SushiSYCL::Runtime::PluginEntry>);

/**************************************************************************/
/* usable_plugin.cpp                                                      */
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
 * @file usable_plugin.cpp
 * @brief Defines a plugin the loader accepts.
 * @author Mustafa Garip
 * @see tests/runtime/plugin_loader/README.md
 */

#include <cstdint>

#include <SushiSYCL/backend_interface/plugin_entry.hpp>
#include <SushiSYCL/version/export.hpp>

#include "named_backend.hpp"

/// @brief Hands over a backend named SY_PLUGIN_NAME.
extern "C" SUSHISYCL_API std::uint32_t
sushisycl_backend_entry(std::uint32_t /*abi_version*/, SushiSYCL::Runtime::Backend** backend)
{
    *backend = new NamedBackend(SY_PLUGIN_NAME);
    return SushiSYCL::Runtime::K_PLUGIN_ABI_VERSION;
}

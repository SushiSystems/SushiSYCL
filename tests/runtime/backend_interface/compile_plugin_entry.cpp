/**************************************************************************/
/* compile_plugin_entry.cpp                                               */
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
 * @file compile_plugin_entry.cpp
 * @brief Checks at compile time that the name a plugin exports is the one its source spells.
 * @author Mustafa Garip
 * @see tests/runtime/backend_interface/README.md
 */

#include <SushiSYCL/backend_interface/plugin_entry.hpp>

#include <string_view>

static_assert(std::string_view(SushiSYCL::Runtime::K_PLUGIN_ENTRY_NAME) ==
              "sushisycl_backend_entry");

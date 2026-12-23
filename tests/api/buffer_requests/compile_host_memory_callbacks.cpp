/**************************************************************************/
/* compile_host_memory_callbacks.cpp                                      */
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
 * @file compile_host_memory_callbacks.cpp
 * @brief Checks at compile time that a program and the library agree on host memory.
 * @author Mustafa Garip
 * @see tests/api/buffer_requests/README.md
 */

#include <SushiSYCL/buffer_requests/host_memory_callbacks.hpp>

#include <type_traits>

using namespace SushiSYCL::Api;

static_assert(std::is_standard_layout_v<HostMemoryCallbacks>);
static_assert(std::is_trivially_copyable_v<HostMemoryCallbacks>);
static_assert(HostMemoryCallbacks{}.allocate == nullptr);

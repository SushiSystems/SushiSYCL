/**************************************************************************/
/* compile_resource_handles.cpp                                           */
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
 * @file compile_resource_handles.cpp
 * @brief Checks that the names of foreign objects are plain data.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/resource_handles.hpp>

#include <type_traits>

namespace experimental = sycl::ext::oneapi::experimental;

static_assert(experimental::resource_fd{3}.file_descriptor == 3);
static_assert(experimental::resource_win32_handle{nullptr}.handle == nullptr);
static_assert(experimental::resource_win32_name{nullptr}.name == nullptr);
static_assert(std::is_trivially_copyable_v<experimental::resource_win32_handle>);

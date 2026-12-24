/**************************************************************************/
/* compile_external_mem.cpp                                               */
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
 * @file compile_external_mem.cpp
 * @brief Checks that the name of imported memory is plain data.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/external_mem.hpp>

#include <type_traits>

using sycl::ext::oneapi::experimental::external_mem;

static_assert(external_mem{}.raw_handle == 0);
static_assert(std::is_trivially_copyable_v<external_mem>);
static_assert(sizeof(external_mem::raw_handle_type) == sizeof(void*));

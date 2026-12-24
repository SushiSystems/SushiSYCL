/**************************************************************************/
/* compile_group_local_memory.cpp                                         */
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
 * @file compile_group_local_memory.cpp
 * @brief Checks that the header of the oneAPI extension declares its functions.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/ext/oneapi/group_local_memory.hpp>

#include <type_traits>
#include <utility>

#include <SushiSYCL/index_space/group.hpp>

static_assert(std::is_same_v<decltype(sycl::ext::oneapi::group_local_memory_for_overwrite<int[4]>(
                                 std::declval<sycl::group<1>>())),
                             decltype(sycl::ext::oneapi::group_local_memory<int[4]>(
                                 std::declval<sycl::group<1>>()))>);

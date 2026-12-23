/**************************************************************************/
/* compile_accessor_declarations.cpp                                      */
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
 * @file compile_accessor_declarations.cpp
 * @brief Checks at compile time what an accessor is that names only its element type.
 * @author Mustafa Garip
 * @see tests/api/access_modes/README.md
 */

#include <SushiSYCL/access_modes/accessor_declarations.hpp>

#include <type_traits>

static_assert(
    std::is_same_v<sycl::accessor<int>,
                   sycl::accessor<int, 1, sycl::access_mode::read_write, sycl::target::device>>);
static_assert(std::is_same_v<sycl::accessor<const int>,
                             sycl::accessor<const int, 1, sycl::access_mode::read>>);
static_assert(std::is_same_v<sycl::host_accessor<const int, 2>,
                             sycl::host_accessor<const int, 2, sycl::access_mode::read>>);

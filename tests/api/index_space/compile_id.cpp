/**************************************************************************/
/* compile_id.cpp                                                         */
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
 * @file compile_id.cpp
 * @brief Checks at compile time what an id holds and converts to.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/id.hpp>

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/index_space/item.hpp>

static_assert(sycl::id<2>()[0] == 0 && sycl::id<2>()[1] == 0);
static_assert(sycl::id(4, 5, 6)[2] == 6);
static_assert(sycl::id<2>(sycl::range<2>(7, 8)) == sycl::id<2>(7, 8));
static_assert(sycl::id<2>(sycl::item<2>({7, 8}, {1, 2})) == sycl::id<2>(1, 2));

static_assert("abc"[sycl::id<1>(1)] == 'b');
static_assert(std::is_convertible_v<sycl::id<1>, std::size_t>);
static_assert(!std::is_convertible_v<sycl::id<2>, std::size_t>);
static_assert(sycl::id<1>(3) == 3 && 3 == sycl::id<1>(3) && sycl::id<1>(3) != 4);
static_assert(std::is_trivially_copyable_v<sycl::id<3>>);
static_assert(sizeof(sycl::id<2>) == 2 * sizeof(std::size_t));

/**************************************************************************/
/* compile_range.cpp                                                      */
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
 * @file compile_range.cpp
 * @brief Checks at compile time what a range counts.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/range.hpp>

#include <cstddef>
#include <type_traits>

static_assert(sycl::range<3>(2, 3, 4).size() == 24);
static_assert(sycl::range(5, 6).get(1) == 6);
static_assert(std::is_same_v<decltype(sycl::range(5, 6)), sycl::range<2>>);
static_assert(sycl::range<3>::dimensions == 3);
static_assert(std::is_convertible_v<std::size_t, sycl::range<1>>);
static_assert(!std::is_convertible_v<sycl::range<1>, std::size_t>);
static_assert(!std::is_default_constructible_v<sycl::range<1>>);
static_assert(std::is_trivially_copyable_v<sycl::range<3>>);

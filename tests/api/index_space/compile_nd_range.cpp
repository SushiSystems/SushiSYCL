/**************************************************************************/
/* compile_nd_range.cpp                                                   */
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
 * @file compile_nd_range.cpp
 * @brief Checks the sizes of an index space with work-groups.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/nd_range.hpp>

#include <type_traits>

namespace
{
    inline constexpr sycl::nd_range<3> K_EXTENT({4, 6, 8}, {2, 3, 4});
} // namespace

static_assert(K_EXTENT.get_global_range() == sycl::range<3>(4, 6, 8));
static_assert(K_EXTENT.get_local_range() == sycl::range<3>(2, 3, 4));
static_assert(K_EXTENT.get_group_range() == sycl::range<3>(2, 2, 2));
static_assert(K_EXTENT == sycl::nd_range<3>({4, 6, 8}, {2, 3, 4}));
static_assert(K_EXTENT != sycl::nd_range<3>({4, 6, 8}, {2, 3, 2}));
static_assert(std::is_trivially_copyable_v<sycl::nd_range<2>>);

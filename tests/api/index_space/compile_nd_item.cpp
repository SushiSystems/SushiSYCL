/**************************************************************************/
/* compile_nd_item.cpp                                                    */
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
 * @file compile_nd_item.cpp
 * @brief Checks the numbers of a work-item in a launch with work-groups.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/nd_item.hpp>

#include <type_traits>

namespace
{
    /// @brief Is the work-item 1, 1, 2 of the group 1, 0, 1.
    inline constexpr sycl::nd_item<3> K_ND_ITEM({{4, 6, 8}, {2, 3, 4}}, {2, 2, 2}, {1, 0, 1},
                                                {1, 1, 2});
} // namespace

static_assert(K_ND_ITEM.get_global_id() == sycl::id<3>(3, 1, 6));
static_assert(K_ND_ITEM.get_global_id(2) == 6);
static_assert(K_ND_ITEM.get_global_linear_id() == (3 * 6 + 1) * 8 + 6);
static_assert(K_ND_ITEM.get_local_id() == sycl::id<3>(1, 1, 2) && K_ND_ITEM.get_local_id(0) == 1);
static_assert(K_ND_ITEM.get_local_linear_id() == (1 * 3 + 1) * 4 + 2);
static_assert(K_ND_ITEM.get_group(0) == 1 && K_ND_ITEM.get_group(1) == 0);
static_assert(K_ND_ITEM.get_group_linear_id() == 5);
static_assert(K_ND_ITEM.get_group_range() == sycl::range<3>(2, 2, 2));
static_assert(K_ND_ITEM.get_group_range(1) == 2);
static_assert(K_ND_ITEM.get_global_range() == sycl::range<3>(4, 6, 8));
static_assert(K_ND_ITEM.get_global_range(1) == 6);
static_assert(K_ND_ITEM.get_local_range() == sycl::range<3>(2, 3, 4));
static_assert(K_ND_ITEM.get_local_range(2) == 4);
static_assert(K_ND_ITEM.get_nd_range() == sycl::nd_range<3>({4, 6, 8}, {2, 3, 4}));
static_assert(K_ND_ITEM.get_group().get_group_id() == sycl::id<3>(1, 0, 1));
static_assert(std::is_trivially_copyable_v<sycl::nd_item<3>>);

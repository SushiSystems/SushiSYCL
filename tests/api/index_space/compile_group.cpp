/**************************************************************************/
/* compile_group.cpp                                                      */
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
 * @file compile_group.cpp
 * @brief Checks what a work-group knows of itself and of the calling work-item.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/group.hpp>

#include <SushiSYCL/index_space/nd_item.hpp>

namespace GroupChecks
{
    /// @brief Returns the group 1, 0, 1 as its work-item at @p local sees it.
    constexpr sycl::group<3> group_seen_from(sycl::id<3> local)
    {
        return sycl::nd_item<3>({{4, 6, 8}, {2, 3, 4}}, {2, 2, 2}, {1, 0, 1}, local).get_group();
    }

    inline constexpr sycl::group<3> K_GROUP = group_seen_from({1, 1, 2});
} // namespace GroupChecks

using GroupChecks::group_seen_from;
using GroupChecks::K_GROUP;

static_assert(K_GROUP.get_group_id() == sycl::id<3>(1, 0, 1));
static_assert(K_GROUP.get_group_id(2) == 1 && K_GROUP[1] == 0);
static_assert(K_GROUP.get_group_linear_id() == 5);
static_assert(K_GROUP.get_group_range() == sycl::range<3>(2, 2, 2));
static_assert(K_GROUP.get_group_linear_range() == 8);
static_assert(K_GROUP.get_local_id() == sycl::id<3>(1, 1, 2) && K_GROUP.get_local_id(2) == 2);
static_assert(K_GROUP.get_local_linear_id() == 18);
static_assert(K_GROUP.get_local_range() == sycl::range<3>(2, 3, 4));
static_assert(K_GROUP.get_max_local_range() == K_GROUP.get_local_range());
static_assert(K_GROUP.get_local_linear_range() == 24);
static_assert(!K_GROUP.leader() && group_seen_from({0, 0, 0}).leader());
static_assert(K_GROUP == group_seen_from({0, 0, 0}));
static_assert(K_GROUP.fence_scope == sycl::memory_scope::work_group);

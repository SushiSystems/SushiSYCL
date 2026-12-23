/**************************************************************************/
/* test_group_barrier.cpp                                                 */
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
 * @file test_group_barrier.cpp
 * @brief Tests that a barrier holds the group it is given.
 * @author Mustafa Garip
 * @see tests/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/group_barrier.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "api/nd_group.hpp"

TEST(Small_GroupBarrier, HoldsTheWorkGroup)
{
    int arrived = 0;
    const std::vector<int> seen = results_of_items(40,
                                                   [&arrived](sycl::nd_item<1> item)
                                                   {
                                                       ++arrived;
                                                       sycl::group_barrier(item.get_group());
                                                       return arrived;
                                                   });
    EXPECT_EQ(std::ranges::count(seen, 40), 40);
}

TEST(Small_GroupBarrier, HoldsTheSubGroup)
{
    int arrived = 0;
    const std::vector<int> seen =
        results_of_items(40,
                         [&arrived](sycl::nd_item<1> item)
                         {
                             ++arrived;
                             sycl::group_barrier(item.get_sub_group(), sycl::memory_scope::device);
                             return arrived;
                         });
    EXPECT_EQ(std::ranges::count(seen, 32), 32);
    EXPECT_EQ(std::ranges::count(seen, 40), 8);
}

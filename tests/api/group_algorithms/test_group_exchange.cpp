/**************************************************************************/
/* test_group_exchange.cpp                                                */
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
 * @file test_group_exchange.cpp
 * @brief Tests which value a work-item gets from another.
 * @author Mustafa Garip
 * @see tests/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/group_exchange.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <vector>

#include "api/nd_group.hpp"

namespace
{
    /// @brief Returns what @p kernel returns for each work-item of a group of 40; it receives the
    /// item and the value of the work-item, its number.
    template <typename Kernel>
    std::vector<int> exchanged(const Kernel& kernel)
    {
        return results_of_items(40,
                                [&kernel](sycl::nd_item<1> item)
                                {
                                    return kernel(item, static_cast<int>(item.get_local_id(0)));
                                });
    }
} // namespace

TEST(Small_GroupExchange, BroadcastsFromTheFirstWorkItem)
{
    const std::vector<int> values = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::group_broadcast(item.get_sub_group(), own);
        });
    EXPECT_EQ(std::ranges::count(values, 0), 32);
    EXPECT_EQ(std::ranges::count(values, 32), 8);
}

TEST(Small_GroupExchange, BroadcastsFromAChosenWorkItem)
{
    const std::vector<int> by_number = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::group_broadcast(item.get_group(), own, 17);
        });
    const std::vector<int> by_place = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::group_broadcast(item.get_group(), own, sycl::id<1>(39));
        });
    EXPECT_EQ(std::ranges::count(by_number, 17), 40);
    EXPECT_EQ(std::ranges::count(by_place, 39), 40);
}

TEST(Small_GroupExchange, ShiftsTowardsTheFirstAndTheLastWorkItem)
{
    const std::vector<int> left = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::shift_group_left(item.get_sub_group(), own, 3);
        });
    const std::vector<int> right = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::shift_group_right(item.get_sub_group(), own);
        });
    EXPECT_EQ(left[0], 3);
    EXPECT_EQ(left[28], 31);
    EXPECT_EQ(left[33], 36);
    EXPECT_EQ(right[1], 0);
    EXPECT_EQ(right[39], 38);
}

TEST(Small_GroupExchange, GivesAWorkItemItsOwnValueForASourceOutside)
{
    const std::vector<int> left = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::shift_group_left(item.get_sub_group(), own, 3);
        });
    const std::vector<int> right = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::shift_group_right(item.get_sub_group(), own);
        });
    EXPECT_EQ(left[31], 31);
    EXPECT_EQ(left[37], 37);
    EXPECT_EQ(right[0], 0);
    EXPECT_EQ(right[32], 32);
}

TEST(Small_GroupExchange, PermutesByTheBitsOfAMask)
{
    const std::vector<int> values = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::permute_group_by_xor(item.get_sub_group(), own, 5);
        });
    EXPECT_EQ(values[0], 5);
    EXPECT_EQ(values[5], 0);
    EXPECT_EQ(values[18], 23);
    EXPECT_EQ(values[34], 39);
}

TEST(Small_GroupExchange, SelectsWhatEachWorkItemAsksFor)
{
    const std::vector<int> values = exchanged(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::select_from_group(item.get_group(), own * 2,
                                           sycl::id<1>(static_cast<std::size_t>(39 - own)));
        });
    for (int item = 0; item < 40; ++item)
    {
        EXPECT_EQ(values[static_cast<std::size_t>(item)], (39 - item) * 2);
    }
}

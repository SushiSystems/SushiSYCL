/**************************************************************************/
/* test_group_reductions.cpp                                              */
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
 * @file test_group_reductions.cpp
 * @brief Tests the reductions and scans of a group.
 * @author Mustafa Garip
 * @see tests/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/group_reductions.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>

#include "api/nd_group.hpp"

namespace
{
    /// @brief Returns what @p kernel returns for each work-item of a group of 40; it receives the
    /// item and the number of the work-item, from 1 on.
    template <typename Kernel>
    std::vector<int> combined_in_group(const Kernel& kernel)
    {
        return results_of_items(40,
                                [&kernel](sycl::nd_item<1> item)
                                {
                                    return kernel(item, static_cast<int>(item.get_local_id(0)) + 1);
                                });
    }
} // namespace

TEST(Small_GroupReductions, CombineTheValuesOfTheGroup)
{
    const std::vector<int> sums = combined_in_group(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::reduce_over_group(item.get_group(), own, sycl::plus<>());
        });
    const std::vector<int> largest = combined_in_group(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::reduce_over_group(item.get_sub_group(), own, sycl::maximum<int>());
        });
    EXPECT_EQ(std::ranges::count(sums, 820), 40);
    EXPECT_EQ(std::ranges::count(largest, 32), 32);
    EXPECT_EQ(std::ranges::count(largest, 40), 8);
}

TEST(Small_GroupReductions, StartFromAFirstValueOfItsOwnType)
{
    const auto sums =
        results_of_items(40,
                         [](sycl::nd_item<1> item)
                         {
                             return sycl::reduce_over_group(item.get_group(), std::uint8_t{200},
                                                            1000, sycl::plus<>());
                         });
    EXPECT_EQ(std::ranges::count(sums, 9000), 40);
}

TEST(Small_GroupReductions, ScanUpToAndWithTheWorkItem)
{
    const std::vector<int> sums = combined_in_group(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::inclusive_scan_over_group(item.get_group(), own, sycl::plus<>());
        });
    const std::vector<int> from_hundred = combined_in_group(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::inclusive_scan_over_group(item.get_sub_group(), own, sycl::plus<>(), 100);
        });
    EXPECT_EQ(sums[0], 1);
    EXPECT_EQ(sums[39], 820);
    EXPECT_EQ(from_hundred[0], 101);
    EXPECT_EQ(from_hundred[32], 133);
}

TEST(Small_GroupReductions, ScanUpToTheWorkItem)
{
    const std::vector<int> sums = combined_in_group(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::exclusive_scan_over_group(item.get_group(), own, sycl::plus<>());
        });
    const std::vector<int> products = combined_in_group(
        [](sycl::nd_item<1> item, int own)
        {
            return sycl::exclusive_scan_over_group(item.get_sub_group(), own % 2 + 1, 3,
                                                   sycl::multiplies<>());
        });
    EXPECT_EQ(sums[0], 0);
    EXPECT_EQ(sums[39], 780);
    EXPECT_EQ(products[0], 3);
    EXPECT_EQ(products[4], 12);
}

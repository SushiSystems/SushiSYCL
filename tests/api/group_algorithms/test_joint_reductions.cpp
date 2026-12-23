/**************************************************************************/
/* test_joint_reductions.cpp                                              */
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
 * @file test_joint_reductions.cpp
 * @brief Tests the reductions and scans of an array by a group.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/joint_reductions.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>

#include "api/nd_group.hpp"

namespace
{
    /// @brief Returns 1, 2 and so on up to @p count.
    std::vector<int> counted_to(std::size_t count)
    {
        std::vector<int> numbers(count);
        std::iota(numbers.begin(), numbers.end(), 1);
        return numbers;
    }
} // namespace

class Small_JointReductions : public ::testing::TestWithParam<std::size_t>
{
    protected:
        const std::vector<int> numbers_ = counted_to(GetParam());
        const int* const first_ = numbers_.data();
        const int* const last_ = first_ + numbers_.size();
};

TEST_P(Small_JointReductions, CombineTheArray)
{
    const auto totals =
        results_of_items(40,
                         [this](sycl::nd_item<1> item)
                         {
                             return joint_reduce(item.get_group(), first_, last_, sycl::plus<>());
                         });
    EXPECT_EQ(std::ranges::count(totals, std::reduce(first_, last_)), 40);
}

TEST_P(Small_JointReductions, StartFromAFirstValueOfItsOwnType)
{
    const auto totals = results_of_items(40,
                                         [this](sycl::nd_item<1> item)
                                         {
                                             return joint_reduce(item.get_sub_group(), first_,
                                                                 last_, 0.5, sycl::plus<>());
                                         });
    EXPECT_EQ(std::ranges::count(totals, std::reduce(first_, last_, 0.5)), 40);
}

TEST_P(Small_JointReductions, ScanUpToAndWithEachElement)
{
    std::vector<int> results(numbers_.size());
    std::vector<int> expected(numbers_.size());
    std::inclusive_scan(first_, last_, expected.begin(), std::plus<>(), 7);
    int* const out = results.data();
    const auto ends = results_of_items(
        40,
        [this, out](sycl::nd_item<1> item)
        {
            return joint_inclusive_scan(item.get_group(), first_, last_, out, sycl::plus<>(), 7);
        });
    EXPECT_EQ(results, expected);
    EXPECT_EQ(std::ranges::count(ends, out + results.size()), 40);
}

TEST_P(Small_JointReductions, ScanUpToEachElementInPlace)
{
    std::vector<int> results = numbers_;
    std::vector<int> expected(numbers_.size());
    std::exclusive_scan(first_, last_, expected.begin(), 0);
    int* const out = results.data();
    int* const end = out + results.size();
    static_cast<void>(results_of_items(40,
                                       [out, end](sycl::nd_item<1> item)
                                       {
                                           return joint_exclusive_scan(item.get_group(), out, end,
                                                                       out, sycl::plus<int>());
                                       }));
    EXPECT_EQ(results, expected);
}

INSTANTIATE_TEST_SUITE_P(Small_Lengths, Small_JointReductions,
                         ::testing::Values(0U, 3U, 40U, 101U));

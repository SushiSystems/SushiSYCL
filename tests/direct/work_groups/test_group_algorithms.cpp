/**************************************************************************/
/* test_group_algorithms.cpp                                              */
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
 * @file test_group_algorithms.cpp
 * @brief Tests what the work-items of a group compute together.
 * @author Mustafa Garip
 * @see tests/direct/work_groups/README.md
 */

#include <SushiSYCL/work_groups/group_algorithms.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "one_group.hpp"

using SushiSYCL::SubGroup;
using SushiSYCL::WorkGroup;

namespace
{
    /// @brief Adds two numbers.
    struct Sum
    {
            std::uint64_t operator()(std::uint64_t left, std::uint64_t right) const
            {
                return left + right;
            }
    };
} // namespace

TEST(Small_GroupAlgorithms, CombineTheValuesOfTheGroup)
{
    const auto totals = results_in_group(40,
                                         [](std::uint64_t self)
                                         {
                                             return SushiSYCL::reduce(WorkGroup(), self, Sum());
                                         });
    EXPECT_EQ(std::ranges::count(totals, 39U * 40U / 2U), 40);
}

TEST(Small_GroupAlgorithms, ScanTheSubGroup)
{
    const auto with_own =
        results_in_group(40,
                         [](std::uint64_t)
                         {
                             return SushiSYCL::inclusive_scan(SubGroup(), std::uint64_t{1}, Sum());
                         });
    const auto before_own = results_in_group(
        40,
        [](std::uint64_t)
        {
            return SushiSYCL::exclusive_scan(SubGroup(), std::uint64_t{1}, std::uint64_t{5}, Sum());
        });
    EXPECT_EQ(with_own[31], 32U);
    EXPECT_EQ(with_own[32], 1U);
    EXPECT_EQ(before_own[0], 5U);
    EXPECT_EQ(before_own[39], 12U);
}

TEST(Small_GroupAlgorithms, SelectTheValueOfOneWorkItem)
{
    const auto values =
        results_in_group(40,
                         [](std::uint64_t self)
                         {
                             return SushiSYCL::select(WorkGroup(), self + 100, std::uint64_t{17});
                         });
    EXPECT_EQ(std::ranges::count(values, 117U), 40);
}

TEST(Small_GroupAlgorithms, AskAllWorkItems)
{
    const auto answers =
        results_in_group(10,
                         [](std::uint64_t self)
                         {
                             const bool has_one = SushiSYCL::any_of(WorkGroup(), self == 9);
                             const bool has_none = SushiSYCL::any_of(WorkGroup(), self == 10);
                             const bool are_all = SushiSYCL::all_of(WorkGroup(), self < 10);
                             const bool are_not_all = SushiSYCL::all_of(WorkGroup(), self < 9);
                             return has_one && !has_none && are_all && !are_not_all ? 1 : 0;
                         });
    EXPECT_EQ(std::ranges::count(answers, 1), 10);
}

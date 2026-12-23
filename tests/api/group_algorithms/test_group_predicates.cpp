/**************************************************************************/
/* test_group_predicates.cpp                                              */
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
 * @file test_group_predicates.cpp
 * @brief Tests the questions a group answers together.
 * @author Mustafa Garip
 * @see tests/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/group_predicates.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include "api/nd_group.hpp"

namespace
{
    /// @brief Returns the answers to the three questions whether a number is lower than @p limit, as
    /// each work-item of a group of 40 gets them.
    std::vector<std::array<bool, 3>> answers_below(std::size_t limit)
    {
        return results_of_items(40,
                                [limit](sycl::nd_item<1> item)
                                {
                                    const auto group = item.get_group();
                                    const bool holds = item.get_local_id(0) < limit;
                                    return std::array<bool, 3>{sycl::any_of_group(group, holds),
                                                               sycl::all_of_group(group, holds),
                                                               sycl::none_of_group(group, holds)};
                                });
    }

    /// @brief Returns how many of @p answers are @p any, @p all and @p none.
    std::ptrdiff_t count_answers(const std::vector<std::array<bool, 3>>& answers, bool any,
                                 bool all, bool none)
    {
        return std::ranges::count(answers, std::array<bool, 3>{any, all, none});
    }
} // namespace

TEST(Small_GroupPredicates, SayWhetherAnyAllOrNoneHold)
{
    EXPECT_EQ(count_answers(answers_below(1), true, false, false), 40);
    EXPECT_EQ(count_answers(answers_below(40), true, true, false), 40);
    EXPECT_EQ(count_answers(answers_below(0), false, false, true), 40);
}

TEST(Small_GroupPredicates, TestTheValueOfEachWorkItem)
{
    const std::vector<std::array<bool, 3>> answers =
        results_of_items(40,
                         [](sycl::nd_item<1> item)
                         {
                             const auto group = item.get_sub_group();
                             const std::size_t value = item.get_local_id(0);
                             const auto is_low = [](std::size_t number)
                             {
                                 return number < 32;
                             };
                             return std::array<bool, 3>{sycl::any_of_group(group, value, is_low),
                                                        sycl::all_of_group(group, value, is_low),
                                                        sycl::none_of_group(group, value, is_low)};
                         });
    EXPECT_EQ(count_answers(answers, true, true, false), 32);
    EXPECT_EQ(count_answers(answers, false, false, true), 8);
}

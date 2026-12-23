/**************************************************************************/
/* test_joint_predicates.cpp                                              */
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
 * @file test_joint_predicates.cpp
 * @brief Tests the questions a group asks about an array.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/joint_predicates.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "api/nd_group.hpp"

namespace
{
    /// @brief Returns the answers of 40 work-items: 1 for any, 2 for all and 4 for none, added up.
    std::vector<int> answers_about(const std::vector<int>& numbers)
    {
        const int* const first = numbers.data();
        const int* const last = first + numbers.size();
        const auto is_odd = [](int number)
        {
            return number % 2 != 0;
        };
        return results_of_items(40,
                                [=](sycl::nd_item<1> item)
                                {
                                    const auto group = item.get_group();
                                    return (joint_any_of(group, first, last, is_odd) ? 1 : 0) +
                                           (joint_all_of(group, first, last, is_odd) ? 2 : 0) +
                                           (joint_none_of(group, first, last, is_odd) ? 4 : 0);
                                });
    }
} // namespace

TEST(Small_JointPredicates, FindTheOneElementThatDiffers)
{
    std::vector<int> numbers(101, 2);
    numbers[77] = 1;
    EXPECT_EQ(std::ranges::count(answers_about(numbers), 1), 40);
}

TEST(Small_JointPredicates, KnowWhatHoldsForAllAndForNone)
{
    EXPECT_EQ(std::ranges::count(answers_about(std::vector<int>(101, 1)), 1 + 2), 40);
    EXPECT_EQ(std::ranges::count(answers_about(std::vector<int>(7, 2)), 4), 40);
    EXPECT_EQ(std::ranges::count(answers_about({}), 2 + 4), 40);
}

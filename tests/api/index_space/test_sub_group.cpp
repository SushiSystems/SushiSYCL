/**************************************************************************/
/* test_sub_group.cpp                                                     */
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
 * @file test_sub_group.cpp
 * @brief Tests the numbers of a sub-group in a running work-group.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/sub_group.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <vector>

#include <SushiSYCL/index_space/nd_item.hpp>

#include "api/nd_group.hpp"

namespace
{
    /// @brief Returns the numbers a function finds that was handed no item.
    std::array<std::size_t, 2> numbers_without_an_item()
    {
        const sycl::sub_group group = sycl::ext::oneapi::this_work_item::get_sub_group();
        return {group.get_group_id()[0], group.get_local_id()[0]};
    }
} // namespace

TEST(Small_SubGroup, KnowsItsNumbersAndThoseOfTheWorkItem)
{
    const std::vector<std::array<std::size_t, 6>> numbers =
        results_of_items(70,
                         [](sycl::nd_item<1> item)
                         {
                             const sycl::sub_group group = item.get_sub_group();
                             return std::array<std::size_t, 6>{
                                 group.get_group_id()[0],        group.get_group_range()[0],
                                 group.get_local_id()[0],        group.get_local_range()[0],
                                 group.get_max_local_range()[0], group.leader() ? 1U : 0U};
                         });
    EXPECT_EQ(numbers[0], (std::array<std::size_t, 6>{0, 3, 0, 32, 32, 1}));
    EXPECT_EQ(numbers[45], (std::array<std::size_t, 6>{1, 3, 13, 32, 32, 0}));
    EXPECT_EQ(numbers[69], (std::array<std::size_t, 6>{2, 3, 5, 6, 32, 0}));
}

TEST(Small_SubGroup, IsReachedByAFunctionWithoutTheItem)
{
    const std::vector<std::array<std::size_t, 2>> numbers =
        results_of_items(70, [](sycl::nd_item<1> /*item*/) { return numbers_without_an_item(); });
    EXPECT_EQ(numbers[45], (std::array<std::size_t, 2>{1, 13}));
}

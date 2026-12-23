/**************************************************************************/
/* test_group_local_memory.cpp                                            */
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
 * @file test_group_local_memory.cpp
 * @brief Tests the local memory a kernel asks for where it uses it.
 * @author Mustafa Garip
 * @see tests/api/memory_spaces/README.md
 */

#include <SushiSYCL/memory_spaces/group_local_memory.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <vector>

#include <SushiSYCL/work_groups/barrier.hpp>

#include "api/nd_group.hpp"

namespace
{
    /// @brief Holds two numbers.
    struct NumberPair
    {
            int first;  /**< Is the first number. */
            int second; /**< Is the second number. */
    };
} // namespace

TEST(Small_GroupLocalMemory, IsSharedByTheGroup)
{
    const std::vector<int> answers = results_of_items(
        40,
        [](sycl::nd_item<1> item)
        {
            const auto numbers =
                sycl::ext::oneapi::group_local_memory_for_overwrite<int[40]>(item.get_group());
            const auto own = static_cast<int>(item.get_local_id(0));
            (*numbers)[own] = own;
            SushiSYCL::barrier(SushiSYCL::WorkGroup());
            return (*numbers)[39 - own] + own;
        });
    EXPECT_EQ(std::ranges::count(answers, 39), 40);
}

TEST(Small_GroupLocalMemory, HoldsAnObjectMadeOnceFromItsArguments)
{
    const std::vector<int> answers =
        results_of_items(40,
                         [](sycl::nd_item<1> item)
                         {
                             const auto pair = sycl::ext::oneapi::group_local_memory<NumberPair>(
                                 item.get_group(), 4, 7);
                             return pair->first * 10 + pair->second;
                         });
    EXPECT_EQ(std::ranges::count(answers, 47), 40);
}

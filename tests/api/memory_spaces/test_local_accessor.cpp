/**************************************************************************/
/* test_local_accessor.cpp                                                */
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
 * @file test_local_accessor.cpp
 * @brief Tests the local memory a command group asks for.
 * @author Mustafa Garip
 * @see tests/api/memory_spaces/README.md
 */

#include <SushiSYCL/memory_spaces/local_accessor.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <vector>

#include <SushiSYCL/work_groups/barrier.hpp>

#include "api/nd_group.hpp"

using SushiSYCL::Api::LocalMemoryPlan;

static_assert(std::is_trivially_copyable_v<sycl::local_accessor<int, 3>>);
static_assert(std::is_same_v<decltype(sycl::local_accessor<int>().get_pointer()),
                             sycl::local_ptr<int>>);

TEST(Small_LocalAccessor, CountsItsElements)
{
    LocalMemoryPlan group;
    const sycl::local_accessor<int, 2> numbers({3, 4}, group);
    EXPECT_EQ(numbers.size(), 12U);
    EXPECT_EQ(numbers.byte_size(), 12 * sizeof(int));
    EXPECT_EQ(numbers.get_range(), sycl::range<2>(3, 4));
    EXPECT_FALSE(numbers.empty());
    EXPECT_TRUE((sycl::local_accessor<int, 2>().empty()));
    EXPECT_EQ(group.size(), 12 * sizeof(int));
}

TEST(Small_LocalAccessor, HasTheHashOfItsCopies)
{
    using Numbers = sycl::local_accessor<int>;
    LocalMemoryPlan group;
    const Numbers first(3, group);
    const Numbers second(3, group);
    const Numbers copy = first;
    EXPECT_EQ(std::hash<Numbers>()(copy), std::hash<Numbers>()(first));
    EXPECT_NE(std::hash<Numbers>()(second), std::hash<Numbers>()(first));
}

TEST(Small_LocalAccessor, ConvertsToOneThatReadsTheSameElements)
{
    static_assert(
        !std::is_convertible_v<sycl::local_accessor<const int>, sycl::local_accessor<int>>);
    LocalMemoryPlan group;
    const sycl::local_accessor<char> letters(3, group);
    const sycl::local_accessor<int> numbers(2, group);
    const auto answers = results_of_items(
        1,
        [&](sycl::nd_item<1>)
        {
            numbers[1] = 7;
            const sycl::local_accessor<const int> read = numbers;
            return read.size() == 2 && read.begin() == numbers.cbegin() && read[1] == 7 ? 1 : 0;
        },
        group.size());
    EXPECT_EQ(std::ranges::count(answers, 1), 1);
}

TEST(Small_LocalAccessor, IsAlignedAndApartFromTheOthers)
{
    LocalMemoryPlan group;
    const sycl::local_accessor<char> letters(3, group);
    const sycl::local_accessor<double, 0> number(group);
    const sycl::local_accessor<std::uint16_t, 3> block({2, 3, 4}, group);
    const auto answers = results_of_items(
        8,
        [&](sycl::nd_item<1> item)
        {
            if (item.get_local_id(0) == 0)
            {
                std::fill(letters.begin(), letters.end(), 'x');
                number = 2.5;
                std::fill(block.begin(), block.end(), std::uint16_t{9});
            }
            SushiSYCL::barrier(SushiSYCL::WorkGroup());
            const double got = number;
            const bool is_aligned =
                reinterpret_cast<std::uintptr_t>(number.get_pointer().get()) % alignof(double) == 0;
            return is_aligned && letters[2] == 'x' && got == 2.5 && block[{1, 2, 3}] == 9 ? 1 : 0;
        },
        group.size());
    EXPECT_EQ(std::ranges::count(answers, 1), 8);
}

TEST(Small_LocalAccessor, ReachesOneElementInEveryWay)
{
    LocalMemoryPlan group;
    const sycl::local_accessor<int, 3> block({2, 3, 4}, group);
    const auto answers = results_of_items(
        24,
        [&](sycl::nd_item<1> item)
        {
            const std::size_t own = item.get_local_id(0);
            block[own / 12][own / 4 % 3][own % 4] = static_cast<int>(own);
            SushiSYCL::barrier(SushiSYCL::WorkGroup());
            const std::size_t other = 23 - own;
            const auto pointer = block.get_multi_ptr<sycl::access::decorated::no>();
            const auto expected = static_cast<int>(other);
            return block[sycl::id<3>(other / 12, other / 4 % 3, other % 4)] == expected &&
                           pointer[static_cast<std::ptrdiff_t>(other)] == expected &&
                           block.get_pointer() == pointer.get()
                       ? 1
                       : 0;
        },
        group.size());
    EXPECT_EQ(std::ranges::count(answers, 1), 24);
}

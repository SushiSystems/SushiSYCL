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
#include <type_traits>
#include <vector>

#include <SushiSYCL/work_groups/barrier.hpp>

#include "api/nd_group.hpp"

/// @brief Adds up the local memory of one command, as the handler of a queue does.
class sycl::handler
{
    public:
        /// @brief Counts the bytes asked for so far.
        std::size_t bytes = 0;
};

inline std::size_t SushiSYCL::Api::reserve_local_memory(sycl::handler& group, std::size_t size,
                                                        std::size_t alignment)
{
    const std::size_t start = (group.bytes + alignment - 1) / alignment * alignment;
    group.bytes = start + size;
    return start;
}

static_assert(std::is_trivially_copyable_v<sycl::local_accessor<int, 3>>);

TEST(Small_LocalAccessor, CountsItsElements)
{
    sycl::handler group;
    const sycl::local_accessor<int, 2> numbers({3, 4}, group);
    EXPECT_EQ(numbers.size(), 12U);
    EXPECT_EQ(numbers.byte_size(), 12 * sizeof(int));
    EXPECT_EQ(numbers.get_range(), sycl::range<2>(3, 4));
    EXPECT_FALSE(numbers.empty());
    EXPECT_TRUE((sycl::local_accessor<int, 2>().empty()));
    EXPECT_EQ(group.bytes, 12 * sizeof(int));
}

TEST(Small_LocalAccessor, IsAlignedAndApartFromTheOthers)
{
    sycl::handler group;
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
                reinterpret_cast<std::uintptr_t>(number.get_pointer()) % alignof(double) == 0;
            return is_aligned && letters[2] == 'x' && got == 2.5 && block[{1, 2, 3}] == 9 ? 1 : 0;
        },
        group.bytes);
    EXPECT_EQ(std::ranges::count(answers, 1), 8);
}

TEST(Small_LocalAccessor, ReachesOneElementInEveryWay)
{
    sycl::handler group;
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
                           pointer[static_cast<std::ptrdiff_t>(other)] == expected
                       ? 1
                       : 0;
        },
        group.bytes);
    EXPECT_EQ(std::ranges::count(answers, 1), 24);
}

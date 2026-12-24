/**************************************************************************/
/* test_memory.cpp                                                        */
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
 * @file test_memory.cpp
 * @brief Tests the copies and fills of a queue, in a source without kernels.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <numeric>
#include <vector>

using sycl::queue;

using Numbers = std::array<int, 256>;

TEST(Medium_QueueMemory, CopiesBytesAndElements)
{
    queue made;
    Numbers source{};
    std::iota(source.begin(), source.end(), 1);
    Numbers bytes{};
    Numbers elements{};
    made.memcpy(bytes.data(), source.data(), sizeof(source));
    made.copy(source.data(), elements.data(), source.size());
    made.wait();
    EXPECT_EQ(bytes, source);
    EXPECT_EQ(elements, source);
}

TEST(Medium_QueueMemory, FillsWithBytesAndPatterns)
{
    queue made;
    Numbers bytes{};
    Numbers patterns{};
    made.memset(bytes.data(), 1, sizeof(bytes));
    made.fill(patterns.data(), -5, patterns.size()).wait();
    made.wait_and_throw();
    EXPECT_EQ(bytes.back(), 0x01010101);
    EXPECT_EQ(patterns.back(), -5);
}

TEST(Medium_QueueMemory, RunsACommandBehindTheOnesItDependsOn)
{
    queue made;
    Numbers first{};
    Numbers second{};
    Numbers third{};
    const sycl::event one = made.fill(first.data(), 1, first.size());
    const sycl::event two = made.fill(second.data(), 2, second.size());
    const sycl::event both =
        made.copy(first.data(), third.data(), third.size() / 2, std::vector<sycl::event>{one, two});
    made.copy(second.data(), third.data() + third.size() / 2, third.size() / 2, both).wait();
    EXPECT_EQ(third.front(), 1);
    EXPECT_EQ(third.back(), 2);
}

TEST(Medium_QueueMemory, RunsTheCommandsOfAnInOrderQueueOneAfterTheOther)
{
    queue made{sycl::property::queue::in_order{}};
    Numbers numbers{};
    Numbers copy{};
    for (int value = 1; value <= 100; ++value)
    {
        made.fill(numbers.data(), value, numbers.size());
    }
    made.copy(numbers.data(), copy.data(), copy.size()).wait();
    EXPECT_EQ(copy.front(), 100);
    EXPECT_EQ(copy.back(), 100);
}

TEST(Medium_QueueMemory, RunsACommandBehindTheOneOfAnotherQueue)
{
    queue upstream;
    queue downstream;
    Numbers numbers{};
    Numbers copy{};
    const sycl::event filled = upstream.fill(numbers.data(), 9, numbers.size());
    downstream.copy(numbers.data(), copy.data(), copy.size(), filled).wait();
    EXPECT_EQ(copy.back(), 9);
}

TEST(Medium_QueueMemory, EndsAHintBehindTheCommandsItDependsOn)
{
    queue made;
    Numbers numbers{};
    const sycl::event filled = made.fill(numbers.data(), 3, numbers.size());
    made.prefetch(numbers.data(), sizeof(numbers), filled).wait();
    EXPECT_EQ(numbers.back(), 3);
    const sycl::event again = made.fill(numbers.data(), 4, numbers.size());
    made.mem_advise(numbers.data(), sizeof(numbers), 0, again).wait();
    EXPECT_EQ(numbers.back(), 4);
    made.submit(
            [&](sycl::handler& group)
            {
                group.depends_on(made.fill(numbers.data(), 5, numbers.size()));
                group.prefetch(numbers.data(), sizeof(numbers));
            })
        .wait();
    EXPECT_EQ(numbers.back(), 5);
}

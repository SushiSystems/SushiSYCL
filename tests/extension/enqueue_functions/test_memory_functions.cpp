/**************************************************************************/
/* test_memory_functions.cpp                                              */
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
 * @file test_memory_functions.cpp
 * @brief Tests the functions that copy, fill and describe memory.
 * @author Mustafa Garip
 * @see tests/extension/enqueue_functions/README.md
 */

#include <SushiSYCL/enqueue_functions/memory_functions.hpp>

#include <gtest/gtest.h>

#include <array>

namespace experimental = sycl::ext::oneapi::experimental;

using Numbers = std::array<int, 16>;

TEST(Medium_MemoryFunctions, WorkInAQueue)
{
    sycl::queue queue{sycl::property::queue::in_order{}};
    Numbers first{};
    Numbers second{};
    Numbers third{};
    experimental::fill(queue, first.data(), 6, first.size());
    experimental::copy(queue, first.data(), second.data(), second.size());
    experimental::memcpy(queue, third.data(), second.data(), sizeof(third));
    experimental::memset(queue, first.data(), 1, sizeof(first));
    experimental::prefetch(queue, first.data(), sizeof(first));
    experimental::mem_advise(queue, first.data(), sizeof(first), 0);
    queue.wait();
    EXPECT_EQ(third.back(), 6);
    EXPECT_EQ(first.back(), 0x01010101);
}

TEST(Medium_MemoryFunctions, WorkInACommandGroup)
{
    sycl::queue queue{sycl::property::queue::in_order{}};
    Numbers first{};
    Numbers second{};
    Numbers third{};
    const auto submit = [&queue](auto give)
    {
        queue.submit(
            [&give](sycl::handler& group)
            {
                give(group);
            });
    };
    submit(
        [&](sycl::handler& group)
        {
            experimental::fill(group, first.data(), 6, first.size());
        });
    submit(
        [&](sycl::handler& group)
        {
            experimental::copy(group, first.data(), second.data(), second.size());
        });
    submit(
        [&](sycl::handler& group)
        {
            experimental::memcpy(group, third.data(), second.data(), sizeof(third));
        });
    submit(
        [&](sycl::handler& group)
        {
            experimental::memset(group, first.data(), 1, sizeof(first));
        });
    submit(
        [&](sycl::handler& group)
        {
            experimental::prefetch(group, first.data(), sizeof(first));
        });
    submit(
        [&](sycl::handler& group)
        {
            experimental::mem_advise(group, first.data(), sizeof(first), 0);
        });
    queue.wait();
    EXPECT_EQ(third.back(), 6);
    EXPECT_EQ(first.back(), 0x01010101);
}

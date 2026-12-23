/**************************************************************************/
/* test_handler.cpp                                                       */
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
 * @file test_handler.cpp
 * @brief Tests what a command group gives its queue.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/handler.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include <SushiSYCL/group_algorithms/group_barrier.hpp>
#include <SushiSYCL/memory_spaces/local_accessor.hpp>
#include <SushiSYCL/queues/queue.hpp>

#include "language_mode.hpp"

/// @brief Names a kernel.
class NamedGroupKernel;

/// @brief Names a kernel with work-groups.
class ReversingKernel;

TEST(Medium_Handler, SY_IN_MODE(RunsItsKernelBehindItsDependencies))
{
    sycl::queue queue;
    std::vector<int> numbers(1000, 0);
    int* const number = numbers.data();
    const sycl::event filled = queue.submit(
        [&](sycl::handler& group)
        {
            group.fill(number, 20, numbers.size());
        });
    const sycl::event added = queue.submit(
        [&](sycl::handler& group)
        {
            group.parallel_for<NamedGroupKernel>(sycl::range(numbers.size()),
                                                 [=](sycl::item<1> item)
                                                 {
                                                     number[item] += 1;
                                                 });
            group.depends_on(filled);
        });
    queue
        .submit(
            [&](sycl::handler& group)
            {
                group.depends_on({filled, added});
                group.single_task(
                    [=]
                    {
                        number[0] *= 2;
                    });
            })
        .wait();
    EXPECT_EQ(numbers[0], 42);
    EXPECT_EQ(numbers[999], 21);
}

TEST(Medium_Handler, SY_IN_MODE(CopiesTheKernelBeforeTheGroupReturns))
{
    sycl::queue queue;
    int written = 0;
    sycl::event task;
    {
        int value = 7;
        task = queue.submit(
            [&](sycl::handler& group)
            {
                group.single_task(
                    [value, out = &written]
                    {
                        *out = value;
                    });
            });
        value = 8;
    }
    task.wait();
    EXPECT_EQ(written, 7);
}

TEST(Medium_Handler, SY_IN_MODE(MayStayWithoutACommand))
{
    sycl::queue queue;
    int number = 0;
    const sycl::event filled = queue.fill(&number, 3, 1);
    queue
        .submit(
            [&](sycl::handler& group)
            {
                group.depends_on(filled);
            })
        .wait();
    EXPECT_EQ(number, 3);
}

TEST(Medium_Handler, SY_IN_MODE(RefusesASecondCommand))
{
    sycl::queue queue;
    int numbers[2] = {};
    try
    {
        queue.submit(
            [&](sycl::handler& group)
            {
                group.memset(&numbers[0], 1, 4);
                group.memset(&numbers[1], 1, 4);
            });
        FAIL() << "two commands were taken";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
    queue.wait();
    EXPECT_EQ(numbers[0], 0);
}

TEST(Medium_Handler, SY_IN_MODE(GivesEachWorkGroupItsLocalAccessors))
{
    constexpr std::size_t K_SIZE = 16;
    sycl::queue queue;
    std::vector<int> reversed(K_SIZE * 50, -1);
    queue
        .submit(
            [&](sycl::handler& group)
            {
                const sycl::local_accessor<char> flag(1, group);
                const sycl::local_accessor<int> numbers(K_SIZE, group);
                group.parallel_for<ReversingKernel>(
                    sycl::nd_range<1>(reversed.size(), K_SIZE),
                    [=, out = reversed.data()](sycl::nd_item<1> item)
                    {
                        const std::size_t own = item.get_local_id(0);
                        if (item.get_group().leader())
                        {
                            flag[0] = 1;
                        }
                        numbers[own] = static_cast<int>(item.get_global_id(0));
                        sycl::group_barrier(item.get_group());
                        out[item.get_global_id(0)] = numbers[K_SIZE - 1 - own] * flag[0];
                    });
            })
        .wait();
    EXPECT_EQ(reversed.front(), 15);
    EXPECT_EQ(reversed.back(), static_cast<int>(reversed.size() - K_SIZE));
}

TEST(Medium_Handler, SY_IN_MODE(RefusesALocalAccessorWithoutWorkGroups))
{
    sycl::queue queue;
    try
    {
        queue.submit(
            [&](sycl::handler& group)
            {
                const sycl::local_accessor<int> numbers(4, group);
                group.parallel_for(sycl::range<1>(4),
                                   [=](sycl::id<1>)
                                   {
                                       static_cast<void>(numbers);
                                   });
            });
        FAIL() << "a kernel without work-groups got local memory";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::kernel_argument);
    }
}

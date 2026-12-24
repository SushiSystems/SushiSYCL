/**************************************************************************/
/* test_buffers.cpp                                                       */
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
 * @file test_buffers.cpp
 * @brief Tests kernels and host tasks that share buffers.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <thread>
#include <vector>

#include <SushiSYCL/accessors/host_accessor.hpp>
#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/buffer_reduction.hpp>

#include "language_mode.hpp"

using sycl::accessor;
using sycl::buffer;
using sycl::host_accessor;
using sycl::range;

namespace
{
    /// @brief Doubles each element of @p numbers and adds one, on @p queue.
    void step(sycl::queue& queue, buffer<int>& numbers)
    {
        queue.submit(
            [&](sycl::handler& group)
            {
                const accessor number(numbers, group);
                group.parallel_for(numbers.get_range(),
                                   [=](sycl::id<1> index)
                                   {
                                       number[index] = number[index] * 2 + 1;
                                   });
            });
    }
} // namespace

TEST(Medium_QueueBuffers, SY_IN_MODE(OrderKernelsOnSeveralQueues))
{
    std::vector<int> numbers(500);
    sycl::queue first;
    sycl::queue second{sycl::property::queue::in_order()};
    {
        buffer shared(numbers);
        for (int round = 0; round < 10; ++round)
        {
            step(first, shared);
            step(second, shared);
        }
    }
    EXPECT_EQ(numbers, std::vector<int>(500, (1 << 20) - 1));
}

TEST(Medium_QueueBuffers, SY_IN_MODE(AddTwoTables))
{
    const std::vector<int> left(12, 5);
    std::vector<int> sums(12);
    sycl::queue queue;
    {
        buffer<int, 2> left_table(left.data(), range<2>(3, 4));
        buffer<int, 2> right_table(range<2>(3, 4));
        buffer<int, 2> sum_table(sums.data(), range<2>(3, 4));
        queue.submit(
            [&](sycl::handler& group)
            {
                const accessor right(right_table, group, sycl::write_only, sycl::no_init);
                group.parallel_for(right_table.get_range(),
                                   [=](sycl::item<2> item)
                                   {
                                       right[item] = static_cast<int>(item.get_linear_id());
                                   });
            });
        queue.submit(
            [&](sycl::handler& group)
            {
                const accessor from(left_table, group, sycl::read_only);
                const accessor<const int, 2> right(right_table, group);
                const auto to = sum_table.get_access<sycl::access_mode::write>(group);
                group.parallel_for(sum_table.get_range(),
                                   [=](sycl::id<2> place)
                                   {
                                       to[place] = from[place] + right[place[0]][place[1]];
                                   });
            });
    }
    EXPECT_EQ(sums, (std::vector<int>{5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}));
}

TEST(Medium_QueueBuffers, SY_IN_MODE(GivePlaceholdersTheirMemoryAtTheLaunch))
{
    std::vector<int> numbers(100, 1);
    sycl::queue queue;
    {
        buffer shared(numbers);
        const accessor later(shared, sycl::read_write);
        const accessor later_on_host(shared, sycl::read_write_host_task);
        for (int round = 0; round < 3; ++round)
        {
            queue.submit(
                [&](sycl::handler& group)
                {
                    group.parallel_for(range<1>(100),
                                       [=, letter = char{1}](sycl::id<1> index)
                                       {
                                           later[index] += letter;
                                       });
                    group.require(later);
                });
        }
        queue.submit(
            [&](sycl::handler& group)
            {
                group.require(later_on_host);
                group.host_task(
                    [later_on_host]
                    {
                        later_on_host[0] = 50;
                    });
            });
    }
    EXPECT_EQ(numbers[0], 50);
    EXPECT_EQ(numbers[99], 4);
}

TEST(Medium_QueueBuffers, SY_IN_MODE(PassFromAKernelToAHostTaskAndBack))
{
    std::vector<int> numbers(100, 1);
    int seen = 0;
    sycl::queue queue;
    {
        buffer shared(numbers);
        step(queue, shared);
        queue.submit(
            [&](sycl::handler& group)
            {
                const accessor number(shared, group, sycl::read_write_host_task);
                group.host_task(
                    [number, &seen]
                    {
                        seen = number[99];
                        number[99] = 10;
                    });
            });
        step(queue, shared);
    }
    EXPECT_EQ(seen, 3);
    EXPECT_EQ(numbers[0], 7);
    EXPECT_EQ(numbers[99], 21);
}

TEST(Medium_QueueBuffers, SY_IN_MODE(WaitForTheHostToFinish))
{
    std::vector<int> numbers(100, 1);
    sycl::queue queue;
    {
        buffer shared(numbers);
        {
            const host_accessor held(shared);
            step(queue, shared);
            held[0] = 4;
        }
        const host_accessor held(shared, sycl::read_only);
        EXPECT_EQ(held[0], 9);
        EXPECT_EQ(held[1], 3);
    }
}

TEST(Medium_QueueBuffers, SY_IN_MODE(TellAHostTaskThatItWouldWaitForItself))
{
    sycl::queue queue;
    buffer<int> shared(1);
    sycl::errc code = sycl::errc::success;
    queue.submit(
        [&](sycl::handler& group)
        {
            const accessor number(shared, group, sycl::write_only_host_task);
            group.host_task(
                [&, number]
                {
                    number[0] = 1;
                    try
                    {
                        const host_accessor held(shared);
                    }
                    catch (const sycl::exception& error)
                    {
                        code = static_cast<sycl::errc>(error.code().value());
                    }
                });
        });
    queue.wait();
    EXPECT_EQ(code, sycl::errc::invalid);
}

TEST(Medium_QueueBuffers, SY_IN_MODE(ReduceToTheElementOfABuffer))
{
    std::vector<long> sums{100};
    std::vector<int> most{100};
    sycl::queue queue;
    {
        buffer sum(sums);
        buffer largest(most);
        queue.submit(
            [&](sycl::handler& group)
            {
                using sycl::property::reduction::initialize_to_identity;
                group.parallel_for(
                    range<1>(1000), sycl::reduction(sum, group, sycl::plus<>()),
                    sycl::reduction(largest, group, 0, sycl::maximum<>(), initialize_to_identity()),
                    [=](sycl::id<1> index, auto& total, auto& peak)
                    {
                        total += static_cast<long>(index[0]);
                        peak.combine(static_cast<int>(index[0] % 60));
                    });
            });
    }
    EXPECT_EQ(sums[0], 100 + 999 * 500);
    EXPECT_EQ(most[0], 59);
}

TEST(Medium_QueueBuffers, SY_IN_MODE(RefuseToReduceToSeveralElements))
{
    sycl::queue queue;
    buffer<int> two(2);
    queue.submit(
        [&](sycl::handler& group)
        {
            try
            {
                static_cast<void>(sycl::reduction(two, group, sycl::plus<>()));
                FAIL() << "a reduction took two elements";
            }
            catch (const sycl::exception& error)
            {
                EXPECT_EQ(error.code(), sycl::errc::invalid);
            }
        });
}

TEST(Medium_QueueBuffers, SY_IN_MODE(LetTwoHalvesOfABufferChangeAlone))
{
    std::vector<int> numbers(200, 1);
    sycl::queue queue;
    {
        buffer shared(numbers);
        buffer<int> low(shared, 0, 100);
        buffer<int> high(shared, 100, 100);
        step(queue, low);
        step(queue, high);
        step(queue, high);
        step(queue, shared);
    }
    EXPECT_EQ(numbers[99], 7);
    EXPECT_EQ(numbers[100], 15);
}

TEST(Medium_QueueBuffers, SY_IN_MODE(OutliveTheProgramsShareOfThem))
{
    sycl::queue queue;
    const auto seen = std::make_shared<int>(0);
    {
        buffer<int> shared(1);
        queue.fill(accessor(shared, sycl::write_only), 6);
        queue.submit(
            [&](sycl::handler& group)
            {
                const accessor number(shared, group, sycl::read_only_host_task);
                group.host_task(
                    [number, seen]
                    {
                        *seen = number[0];
                    });
            });
    }
    queue.wait();
    EXPECT_EQ(*seen, 6);
}

TEST(Medium_QueueBuffers, SY_IN_MODE(CountTheStepsOfSeveralThreads))
{
    constexpr int K_THREADS = 4;
    constexpr int K_STEPS = 40;
    std::vector<int> numbers(64);
    std::vector<int> others(64);
    {
        buffer shared(numbers);
        buffer other(others);
        const auto count_up = [&shared, &other]
        {
            sycl::queue queue;
            for (int step = 0; step < K_STEPS; ++step)
            {
                queue.submit(
                    [&](sycl::handler& group)
                    {
                        const accessor number(shared, group);
                        const accessor copy(other, group, sycl::write_only);
                        group.parallel_for(range<1>(64),
                                           [=](sycl::id<1> index)
                                           {
                                               number[index] += 1;
                                               copy[index] = number[index] * 2;
                                           });
                    });
                const host_accessor held(shared, sycl::read_only);
                static_cast<void>(held[0]);
            }
        };
        std::vector<std::thread> threads;
        for (int thread = 0; thread < K_THREADS; ++thread)
        {
            threads.emplace_back(count_up);
        }
        for (std::thread& thread : threads)
        {
            thread.join();
        }
    }
    EXPECT_EQ(numbers, std::vector<int>(64, K_THREADS * K_STEPS));
    EXPECT_EQ(others, std::vector<int>(64, 2 * K_THREADS * K_STEPS));
}

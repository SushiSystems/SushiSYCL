/**************************************************************************/
/* test_buffer_mutex.cpp                                                  */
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
 * @file test_buffer_mutex.cpp
 * @brief Tests kernels, host accessors and a program that change one buffer behind a mutex.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include <SushiSYCL/accessors/host_accessor.hpp>

#include "language_mode.hpp"

using sycl::accessor;
using sycl::buffer;

namespace
{
    /// @brief Adds one to each element of @p numbers on @p queue.
    void add_one(sycl::queue& queue, buffer<int>& numbers)
    {
        queue.submit(
            [&](sycl::handler& group)
            {
                const accessor number(numbers, group);
                group.parallel_for(numbers.get_range(),
                                   [=](sycl::id<1> index)
                                   {
                                       ++number[index];
                                   });
            });
    }

    /// @brief Returns the properties of a buffer behind @p mutex.
    sycl::property_list behind(std::mutex& mutex)
    {
        return {sycl::property::buffer::use_mutex(mutex)};
    }
} // namespace

TEST(Medium_BufferBehindAMutex, SY_IN_MODE(HasTheProgramSeeEachKernelAndEachKernelTheProgram))
{
    std::mutex mutex;
    std::vector<int> numbers(300, 0);
    sycl::queue queue;
    int mistakes = 0;
    {
        buffer<int> shared(numbers.data(), sycl::range<1>(300), behind(mutex));
        for (int round = 0; round < 20; ++round)
        {
            add_one(queue, shared);
            const std::lock_guard<std::mutex> program(mutex);
            mistakes += numbers == std::vector<int>(300, round * 11 + 1) ? 0 : 1;
            for (int& number : numbers)
            {
                number += 10;
            }
        }
    }
    EXPECT_EQ(mistakes, 0);
    EXPECT_EQ(numbers, std::vector<int>(300, 220));
}

TEST(Medium_BufferBehindAMutex, SY_IN_MODE(KeepsTheChangesOfThreeThreads))
{
    constexpr int K_ROUNDS = 60;
    std::mutex mutex;
    const std::shared_ptr<int[]> numbers(new int[100]());
    sycl::queue queue;
    {
        buffer<int> shared(numbers, sycl::range<1>(100), behind(mutex));
        std::thread kernels(
            [&]
            {
                for (int round = 0; round < K_ROUNDS; ++round)
                {
                    add_one(queue, shared);
                }
            });
        std::thread accessors(
            [&]
            {
                for (int round = 0; round < K_ROUNDS; ++round)
                {
                    const sycl::host_accessor number(shared);
                    for (int index = 0; index < 100; ++index)
                    {
                        ++number[index];
                    }
                }
            });
        for (int round = 0; round < K_ROUNDS; ++round)
        {
            const std::lock_guard<std::mutex> program(mutex);
            for (int index = 0; index < 100; ++index)
            {
                ++numbers[index];
            }
        }
        kernels.join();
        accessors.join();
    }
    EXPECT_EQ(std::vector<int>(numbers.get(), numbers.get() + 100),
              std::vector<int>(100, 3 * K_ROUNDS));
}

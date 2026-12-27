/**************************************************************************/
/* test_kernels.cpp                                                       */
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
 * @file test_kernels.cpp
 * @brief Tests the kernels a queue runs without a command group.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <vector>

#include "language_mode.hpp"
#include "shared_vector.hpp"

/// @brief Names a kernel.
class NamedQueueKernel;

TEST(Medium_QueueKernels, SY_IN_MODE(RunOncePerItemWithItsPlace))
{
    sycl::queue queue;
    SharedVector<std::size_t> places = shared_vector<std::size_t>(queue, 3 * 5 * 7, 0);
    std::size_t* const place = places.data();
    queue
        .parallel_for(sycl::range<3>(3, 5, 7),
                      [=](sycl::item<3> item)
                      {
                          place[(item[0] * 5 + item[1]) * 7 + item[2]] += item.get_linear_id() + 1;
                      })
        .wait();
    for (std::size_t index = 0; index < places.size(); ++index)
    {
        ASSERT_EQ(places[index], index + 1);
    }
}

TEST(Medium_QueueKernels, SY_IN_MODE(TakeAnIdANumberOrAnItem))
{
    sycl::queue queue{sycl::property::queue::in_order{}};
    SharedVector<int> numbers = shared_vector(queue, 1000, 0);
    int* const number = numbers.data();
    queue.parallel_for(1000,
                       [=](sycl::id<1> index)
                       {
                           number[index] += 1;
                       });
    queue.parallel_for(sycl::range(1000),
                       [=](std::size_t index)
                       {
                           number[index] += 10;
                       });
    queue.parallel_for(sycl::range(1000),
                       [=](int index)
                       {
                           number[index] += 100;
                       });
    queue.parallel_for({10, 100},
                       [=](auto item)
                       {
                           number[item.get_linear_id()] += 1000;
                       });
    queue.wait();
    EXPECT_EQ(on_host(numbers), std::vector<int>(1000, 1111));
}

TEST(Medium_QueueKernels, SY_IN_MODE(RunASingleTaskOnce))
{
    sycl::queue queue;
    SharedVector<int> runs = shared_vector(queue, 1, 0);
    int* const run = runs.data();
    queue
        .single_task<NamedQueueKernel>(
            [=]
            {
                ++*run;
            })
        .wait();
    EXPECT_EQ(runs[0], 1);
}

TEST(Medium_QueueKernels, SY_IN_MODE(FillAnArrayOfTheStandardLibrary))
{
    sycl::queue queue;
    SharedVector<int> sums = shared_vector<int>(queue, 4, 0);
    int* const sum = sums.data();
    queue
        .parallel_for(sycl::range<1>(4),
                      [=](sycl::id<1> index)
                      {
                          std::array<int, 5> numbers;
                          numbers.fill(static_cast<int>(index[0]));
                          for (const int number : numbers)
                          {
                              sum[index[0]] += number;
                          }
                      })
        .wait();
    EXPECT_EQ(std::vector<int>(sums.begin(), sums.end()), (std::vector<int>{0, 5, 10, 15}));
}

TEST(Medium_QueueKernels, SY_IN_MODE(RunBehindTheCommandsTheyDependOn))
{
    sycl::queue queue;
    SharedVector<int> numbers = shared_vector(queue, 4096, 0);
    int* const number = numbers.data();
    sycl::event last = queue.fill(number, 1, numbers.size());
    for (int round = 0; round < 10; ++round)
    {
        last = queue.parallel_for(sycl::range(numbers.size()), last,
                                  [=](sycl::id<1> index)
                                  {
                                      number[index] *= 2;
                                  });
    }
    last.wait();
    EXPECT_EQ(on_host(numbers), std::vector<int>(4096, 1024));
}

TEST(Medium_QueueKernels, SY_IN_MODE(FillWithAPatternOfEightBytes))
{
    sycl::queue queue;
    SharedVector<double> numbers = shared_vector(queue, 100, 0.0);
    queue.fill(numbers.data(), 2.5, numbers.size()).wait();
    EXPECT_EQ(on_host(numbers), std::vector<double>(100, 2.5));
}

TEST(Medium_QueueKernels, SY_IN_MODE(RunNothingOverAnEmptyRange))
{
    sycl::queue queue;
    SharedVector<int> runs = shared_vector(queue, 1, 0);
    int* const run = runs.data();
    queue
        .parallel_for(sycl::range<2>(4, 0),
                      [=](sycl::id<2>)
                      {
                          ++*run;
                      })
        .wait();
    EXPECT_EQ(runs[0], 0);
}

/**************************************************************************/
/* test_kernel_functions.cpp                                              */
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
 * @file test_kernel_functions.cpp
 * @brief Tests the functions that launch a kernel.
 * @author Mustafa Garip
 * @see tests/extension/enqueue_functions/README.md
 */

#include <SushiSYCL/enqueue_functions/kernel_functions.hpp>

#include <gtest/gtest.h>

#include <numeric>
#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/reduction.hpp>

#include "language_mode.hpp"
#include "shared_vector.hpp"

namespace experimental = sycl::ext::oneapi::experimental;

/// @brief Names a kernel.
class NamedFunctionKernel;

namespace
{
    /// @brief Returns the numbers 1 to 32 for the kernels of @p queue.
    SharedVector<int> first_numbers(const sycl::queue& queue)
    {
        SharedVector<int> numbers = shared_vector(queue, 32, 0);
        std::iota(numbers.begin(), numbers.end(), 1);
        return numbers;
    }
} // namespace

TEST(Medium_KernelFunctions, SY_IN_MODE(RunInAQueue))
{
    sycl::queue queue{sycl::property::queue::in_order{}};
    SharedVector<int> numbers = first_numbers(queue);
    int* const number = numbers.data();
    experimental::single_task<NamedFunctionKernel>(queue,
                                                   [=]
                                                   {
                                                       number[0] = 100;
                                                   });
    experimental::parallel_for(queue, sycl::range<1>(32),
                               [=](sycl::id<1> index)
                               {
                                   number[index] *= 2;
                               });
    experimental::nd_launch(queue, sycl::nd_range<1>(32, 8),
                            [=](sycl::nd_item<1> item)
                            {
                                number[item.get_global_id(0)] +=
                                    static_cast<int>(item.get_local_range(0));
                            });
    queue.wait();
    EXPECT_EQ(numbers[0], 208);
    EXPECT_EQ(numbers[31], 72);
}

TEST(Medium_KernelFunctions, SY_IN_MODE(RunInACommandGroupWithAConfiguration))
{
    sycl::queue queue{sycl::property::queue::in_order{}};
    SharedVector<int> numbers = first_numbers(queue);
    int* const number = numbers.data();
    queue.submit(
        [&](sycl::handler& group)
        {
            experimental::parallel_for(group, experimental::launch_config(sycl::range<1>(32)),
                                       [=](sycl::id<1> index)
                                       {
                                           number[index] *= 3;
                                       });
        });
    queue.submit(
        [&](sycl::handler& group)
        {
            experimental::nd_launch(group, experimental::launch_config(sycl::nd_range<1>(32, 4)),
                                    [=](sycl::nd_item<1> item)
                                    {
                                        number[item.get_global_id(0)] += 1;
                                    });
        });
    queue.wait();
    EXPECT_EQ(numbers[0], 4);
    EXPECT_EQ(numbers[31], 97);
}

TEST(Medium_KernelFunctions, SY_IN_MODE(TakeReductionsBehindTheKernel))
{
    sycl::queue queue{sycl::property::queue::in_order{}};
    const SharedVector<int> numbers = first_numbers(queue);
    const int* const number = numbers.data();
    SharedVector<int> total = shared_vector(queue, 1, 0);
    experimental::parallel_for(
        queue, sycl::range<1>(32),
        [=](sycl::id<1> index, auto& sum)
        {
            sum += number[index];
        },
        sycl::reduction(total.data(), sycl::plus<>()));
    queue.wait();
    EXPECT_EQ(total[0], 528);
}

TEST(Medium_KernelFunctions, SY_IN_MODE(RunAHostTask))
{
    sycl::queue queue{sycl::property::queue::in_order{}};
    int number = 0;
    experimental::host_task(queue,
                            [&number]
                            {
                                number = 5;
                            });
    queue.submit(
        [&](sycl::handler& group)
        {
            experimental::host_task(group,
                                    [&number]
                                    {
                                        number *= 2;
                                    });
        });
    queue.wait();
    EXPECT_EQ(number, 10);
}

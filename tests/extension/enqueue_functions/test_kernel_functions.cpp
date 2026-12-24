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
 * @brief Tests the functions that launch a kernel on the host device.
 * @author Mustafa Garip
 * @see tests/extension/enqueue_functions/README.md
 */

#include <SushiSYCL/enqueue_functions/kernel_functions.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/reduction.hpp>

#include "language_mode.hpp"

namespace experimental = sycl::ext::oneapi::experimental;

/// @brief Names a kernel.
class NamedFunctionKernel;

namespace
{
    /// @brief Holds the numbers 1 to 32 in a queue that runs its commands in order.
    class Medium_KernelFunctions : public ::testing::Test
    {
        protected:
            void SetUp() override
            {
                for (std::size_t index = 0; index < numbers_.size(); ++index)
                {
                    numbers_[index] = static_cast<int>(index) + 1;
                }
            }

            sycl::queue queue_{sycl::property::queue::in_order{}};
            std::vector<int> numbers_ = std::vector<int>(32, 0);
            int sum_ = 0;
    };
} // namespace

TEST_F(Medium_KernelFunctions, SY_IN_MODE(RunInAQueue))
{
    int* const number = numbers_.data();
    experimental::single_task<NamedFunctionKernel>(queue_,
                                                   [=]
                                                   {
                                                       number[0] = 100;
                                                   });
    experimental::parallel_for(queue_, sycl::range<1>(32),
                               [=](sycl::id<1> index)
                               {
                                   number[index] *= 2;
                               });
    experimental::nd_launch(queue_, sycl::nd_range<1>(32, 8),
                            [=](sycl::nd_item<1> item)
                            {
                                number[item.get_global_id(0)] +=
                                    static_cast<int>(item.get_local_range(0));
                            });
    queue_.wait();
    EXPECT_EQ(numbers_[0], 208);
    EXPECT_EQ(numbers_[31], 72);
}

TEST_F(Medium_KernelFunctions, SY_IN_MODE(RunInACommandGroupWithAConfiguration))
{
    int* const number = numbers_.data();
    queue_.submit(
        [&](sycl::handler& group)
        {
            experimental::parallel_for(group, experimental::launch_config(sycl::range<1>(32)),
                                       [=](sycl::id<1> index)
                                       {
                                           number[index] *= 3;
                                       });
        });
    queue_.submit(
        [&](sycl::handler& group)
        {
            experimental::nd_launch(group, experimental::launch_config(sycl::nd_range<1>(32, 4)),
                                    [=](sycl::nd_item<1> item)
                                    {
                                        number[item.get_global_id(0)] += 1;
                                    });
        });
    queue_.wait();
    EXPECT_EQ(numbers_[0], 4);
    EXPECT_EQ(numbers_[31], 97);
}

TEST_F(Medium_KernelFunctions, SY_IN_MODE(TakeReductionsBehindTheKernel))
{
    const int* const number = numbers_.data();
    experimental::parallel_for(
        queue_, sycl::range<1>(32),
        [=](sycl::id<1> index, auto& sum)
        {
            sum += number[index];
        },
        sycl::reduction(&sum_, sycl::plus<>()));
    queue_.wait();
    EXPECT_EQ(sum_, 528);
}

TEST_F(Medium_KernelFunctions, SY_IN_MODE(RunAHostTask))
{
    experimental::host_task(queue_,
                            [this]
                            {
                                sum_ = 5;
                            });
    queue_.submit(
        [this](sycl::handler& group)
        {
            experimental::host_task(group,
                                    [this]
                                    {
                                        sum_ *= 2;
                                    });
        });
    queue_.wait();
    EXPECT_EQ(sum_, 10);
}

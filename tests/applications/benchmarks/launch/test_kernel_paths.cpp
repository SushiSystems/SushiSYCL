/**************************************************************************/
/* test_kernel_paths.cpp                                                  */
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
 * @file test_kernel_paths.cpp
 * @brief Tests that every path launches its kernel, on the device of the CPU.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/launch/README.md
 */

#include "kernel_paths.hpp"

#include <cstddef>
#include <memory>
#include <string_view>
#include <vector>

#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/queues/queue_properties.hpp>

#include <gtest/gtest.h>

using LaunchBenchmark::LaunchPath;

TEST(Medium_KernelPaths, TheWaysOfAProgramLaunchAndEnd)
{
    const sycl::queue queue{sycl::cpu_selector_v, sycl::property::queue::in_order{}};
    std::vector<std::string_view> names;

    for (const std::unique_ptr<LaunchPath>& path : LaunchBenchmark::open_sycl_paths(queue, 8))
    {
        names.push_back(path->name());
        EXPECT_TRUE(path->launch()) << path->name();
        EXPECT_TRUE(path->wait()) << path->name();
    }

    EXPECT_EQ(names,
              (std::vector<std::string_view>{"sycl_parallel_for", "sycl_nd_launch",
                                             "sycl_submit_pointer", "sycl_submit_accessor"}));
}

TEST(Medium_KernelPaths, TheCorePathLaunchesTheKernelAProgramLaunchedBefore)
{
    const sycl::queue queue{sycl::cpu_selector_v, sycl::property::queue::in_order{}};
    ASSERT_TRUE(LaunchBenchmark::open_sycl_paths(queue, 8).front()->launch());

    const std::unique_ptr<LaunchPath> core =
        LaunchBenchmark::open_core_path(LaunchBenchmark::CoreQueue::open(queue), 8);

    EXPECT_TRUE(core->launch());
    EXPECT_TRUE(core->wait());
}

TEST(Medium_KernelPaths, AGroupTheDeviceDoesNotTakeIsRefused)
{
    const sycl::queue queue{sycl::cpu_selector_v, sycl::property::queue::in_order{}};
    constexpr std::size_t K_TOO_MANY = std::size_t{1} << 40;

    EXPECT_FALSE(LaunchBenchmark::open_sycl_paths(queue, K_TOO_MANY).front()->launch());
}

TEST(Medium_KernelPaths, TheArgumentHoldsAtLeastTheShapeAndThePointer)
{
    EXPECT_GE(LaunchBenchmark::kernel_argument_size(), sizeof(sycl::nd_range<1>) + sizeof(int*));
}

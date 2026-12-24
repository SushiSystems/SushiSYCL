/**************************************************************************/
/* test_core_queue.cpp                                                    */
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
 * @file test_core_queue.cpp
 * @brief Tests the queue of the runtime the core path launches into, on the device of the CPU.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/launch/README.md
 */

#include "core_queue.hpp"

#include <array>
#include <memory>

#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/status/status.hpp>

#include <gtest/gtest.h>

using LaunchBenchmark::CoreQueue;
using SushiSYCL::Status;

TEST(Medium_CoreQueue, AWaitEndsBehindTheCommandsOfTheQueue)
{
    const sycl::queue queue{sycl::cpu_selector_v};
    const std::unique_ptr<CoreQueue> core = CoreQueue::open(queue);
    ASSERT_NE(core, nullptr);
    std::array<unsigned, 1024> numbers{};

    EXPECT_EQ(core->set(numbers.data(), {7, 4}, numbers.size()), Status::Ok);
    EXPECT_EQ(core->wait(), Status::Ok);

    EXPECT_EQ(numbers.front(), 7U);
    EXPECT_EQ(numbers.back(), 7U);
}

TEST(Medium_CoreQueue, AKernelNoQueueLaunchedBeforeIsRefused)
{
    const sycl::queue queue{sycl::cpu_selector_v};
    const std::unique_ptr<CoreQueue> core = CoreQueue::open(queue);
    ASSERT_NE(core, nullptr);
    SushiSYCL::Runtime::KernelSlot slot;
    SushiSYCL::LaunchRequest request;
    request.kernel = &slot;

    EXPECT_EQ(core->launch(request), Status::Unsupported);
}

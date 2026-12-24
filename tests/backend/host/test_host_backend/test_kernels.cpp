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
 * @brief Tests the launch of kernels on the host device.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <type_traits>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/backend_interface/kernel_loader.hpp>

#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

TEST(Medium_HostKernels, RunOncePerItemWithItsIndices)
{
    const std::unique_ptr<Context> context = open_host(4);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    std::vector<int> runs(7 * 11 * 13, 0);
    int* const run = runs.data();
    const auto kernel = [run](std::uint64_t slice, std::uint64_t row, std::uint64_t column)
    {
        ++run[(slice * 11 + row) * 13 + column];
    };
    ASSERT_EQ(stream->launch(launch_of(kernel, {7, 11, 13})), Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(std::ranges::count(runs, 1), 7 * 11 * 13);
}

TEST(Medium_HostKernels, AreLaunchedByTheHandleTheContextGivesThem)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    int runs = 0;
    const auto kernel = [&runs](std::uint64_t, std::uint64_t, std::uint64_t)
    {
        ++runs;
    };
    SushiSYCL::Runtime::KernelLaunch launch = launch_of(kernel, K_ONE_ITEM);
    const SushiSYCL::Runtime::KernelCode code{
        "count", &SushiSYCL::TargetHost::K_RANGE_KERNEL<std::remove_const_t<decltype(kernel)>>, {}};
    launch.kernel = context->kernels().load(code).value();
    EXPECT_EQ(context->kernels().describe(launch.kernel).value().largest_group, 0U);
    ASSERT_EQ(stream->launch(launch), Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(runs, 1);
}

TEST(Medium_HostKernels, RunNothingOverAnEmptyRange)
{
    const std::unique_ptr<Context> context = open_host(2);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    std::atomic<int> runs{0};
    const auto kernel = [&runs](std::uint64_t, std::uint64_t, std::uint64_t)
    {
        ++runs;
    };
    ASSERT_EQ(stream->launch(launch_of(kernel, {1, 0, 5})), Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(runs, 0);
}

TEST(Medium_HostKernels, KeepTheKernelObjectOfTheLaunch)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    std::atomic<bool> may_start{false};
    const auto gate = [&may_start](std::uint64_t, std::uint64_t, std::uint64_t)
    {
        may_start.wait(false);
    };
    ASSERT_EQ(stream->launch(launch_of(gate, {1, 1, 1})), Status::Ok);

    int written = 0;
    struct Write
    {
            int* target;
            int value;

            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
                *target = value;
            }
    };
    Write write{&written, 5};
    ASSERT_EQ(stream->launch(launch_of(write, {1, 1, 1})), Status::Ok);
    write.value = 9;
    may_start = true;
    may_start.notify_all();
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(written, 5);
}

TEST(Medium_HostKernels, KeepTheAlignmentOfTheKernelObject)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    struct alignas(256) Aligned
    {
            std::uintptr_t* address;

            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
                *address = reinterpret_cast<std::uintptr_t>(this);
            }
    };
    std::uintptr_t address = 1;
    ASSERT_EQ(stream->launch(launch_of(Aligned{&address}, {1, 1, 1})), Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(address % 256, 0U);
}

TEST(Medium_HostKernels, RefuseGroupsTheyWereNotCompiledForAndLeaveTheStreamUsable)
{
    const SushiLog::LogCapture capture;
    const std::unique_ptr<Context> context = open_host(2);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    std::atomic<int> runs{0};
    const auto kernel = [&runs](std::uint64_t, std::uint64_t, std::uint64_t)
    {
        ++runs;
    };
    KernelLaunch grouped = launch_of(kernel, {1, 1, 8});
    grouped.local_range = {1, 1, 4};
    EXPECT_EQ(stream->launch(grouped), Status::Unsupported);
    EXPECT_EQ(capture.records().size(), 1U);
    EXPECT_EQ(stream->launch(launch_of(kernel, {1, 1, 8})), Status::Ok);
    EXPECT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(runs, 8);
}

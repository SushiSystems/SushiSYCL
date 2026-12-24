/**************************************************************************/
/* test_groups.cpp                                                        */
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
 * @file test_groups.cpp
 * @brief Tests how the host runs kernels with work-groups.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

#include <SushiSYCL/group_progress/cooperative_launch.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/host_target.hpp>

#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::GroupScope;
using SushiSYCL::MemoryScope;
using SushiSYCL::Status;
using SushiSYCL::WorkItemPlace;
using SushiSYCL::TargetHost::HostTarget;

TEST(Medium_HostGroups, RunEachWorkItemOnceWithItsPlace)
{
    const std::unique_ptr<Context> context = open_host(4);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    std::vector<int> runs(4 * 6 * 10, 0);
    int* const run = runs.data();
    const auto kernel = [run](const WorkItemPlace& place)
    {
        const std::uint64_t slice = place.group[0] * 2 + place.local[0];
        const std::uint64_t row = place.group[1] * 3 + place.local[1];
        const std::uint64_t column = place.group[2] * 5 + place.local[2];
        ++run[(slice * 6 + row) * 10 + column];
    };
    ASSERT_EQ(stream->launch(launch_of(kernel, {4, 6, 10}, {2, 3, 5})), Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(std::ranges::count(runs, 1), 4 * 6 * 10);
}

TEST(Medium_HostGroups, WaitAtTheirBarriersOnEveryWorker)
{
    constexpr std::uint64_t K_GROUPS = 200;
    constexpr std::uint64_t K_SIZE = 48;
    const std::unique_ptr<Context> context = open_host(4);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    std::vector<int> values(K_GROUPS * K_SIZE, 0);
    std::atomic<int> mistakes{0};
    const auto kernel = [values = values.data(), &mistakes](const WorkItemPlace& place)
    {
        int* const own = values + place.group[2] * K_SIZE;
        for (int round = 1; round <= 3; ++round)
        {
            own[place.local[2]] = round;
            HostTarget::barrier(GroupScope::WorkGroup, MemoryScope::WorkGroup);
            if (own[(place.local[2] + 7) % K_SIZE] != round)
            {
                ++mistakes;
            }
            HostTarget::barrier(GroupScope::WorkGroup, MemoryScope::WorkGroup);
        }
    };
    ASSERT_EQ(stream->launch(launch_of(kernel, {1, 1, K_GROUPS * K_SIZE}, {1, 1, K_SIZE})),
              Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(mistakes, 0);
    EXPECT_EQ(std::ranges::count(values, 3), K_GROUPS * K_SIZE);
}

TEST(Medium_HostGroups, HaveTheDynamicLocalMemoryOfTheLaunch)
{
    constexpr std::uint64_t K_SIZE = 16;
    const std::unique_ptr<Context> context = open_host(3);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    std::vector<std::uint64_t> sums(60, 0);
    const auto kernel = [sums = sums.data()](const WorkItemPlace& place)
    {
        auto* const local = static_cast<std::uint64_t*>(HostTarget::dynamic_local_base());
        local[place.local[2]] = place.group[2] + place.local[2];
        HostTarget::barrier(GroupScope::WorkGroup, MemoryScope::WorkGroup);
        if (place.local[2] == 0)
        {
            for (std::uint64_t item = 0; item < K_SIZE; ++item)
            {
                sums[place.group[2]] += local[item];
            }
        }
    };
    KernelLaunch launch = launch_of(kernel, {1, 1, sums.size() * K_SIZE}, {1, 1, K_SIZE});
    launch.dynamic_local_size = K_SIZE * sizeof(std::uint64_t);
    ASSERT_EQ(stream->launch(launch), Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    for (std::uint64_t group = 0; group < sums.size(); ++group)
    {
        // A group adds its own number 16 times and 0 + 1 + ... + 15 once.
        EXPECT_EQ(sums[group], group * K_SIZE + 120);
    }
}

TEST(Medium_HostGroups, RefuseAKernelWithoutThem)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const auto kernel = [](const WorkItemPlace&)
    {
    };
    EXPECT_EQ(stream->launch(launch_of(kernel, {1, 1, 8}, {0, 0, 0})), Status::Unsupported);
}

TEST(Medium_HostGroups, RunAtOnceWhenTheyWaitForEachOther)
{
    constexpr std::uint32_t K_THREADS = 3;
    const std::unique_ptr<Context> context = open_host(K_THREADS);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    auto* const cooperation = context->capability<CooperativeLaunchCapability>();
    ASSERT_NE(cooperation, nullptr);
    std::atomic<std::uint32_t> arrived{0};
    std::atomic<std::uint32_t> left{0};
    // A group leaves only once every group has come, so one thread for two of them never ends.
    const auto kernel = [&arrived, &left](const WorkItemPlace&)
    {
        ++arrived;
        while (arrived < K_THREADS)
        {
            std::this_thread::yield();
        }
        ++left;
    };
    const KernelLaunch launch = launch_of(kernel, {1, 1, K_THREADS}, {1, 1, 1});
    ASSERT_EQ(cooperation->most_groups(launch).value(), K_THREADS);
    ASSERT_EQ(cooperation->launch(*stream, launch), Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(left, K_THREADS);
}

TEST(Medium_HostGroups, OfSeveralStreamsWaitForEachOtherOneLaunchAtATime)
{
    constexpr std::uint32_t K_GROUPS = 2;
    constexpr int K_STREAMS = 3;
    const std::unique_ptr<Context> context = open_host(K_GROUPS);
    auto* const cooperation = context->capability<CooperativeLaunchCapability>();
    ASSERT_NE(cooperation, nullptr);
    std::atomic<std::uint32_t> arrived{0};
    const auto kernel = [&arrived](const WorkItemPlace&)
    {
        const std::uint32_t launch_end = arrived++ / K_GROUPS * K_GROUPS + K_GROUPS;
        while (arrived < launch_end)
        {
            std::this_thread::yield();
        }
    };
    const KernelLaunch launch = launch_of(kernel, {1, 1, K_GROUPS}, {1, 1, 1});
    std::vector<std::unique_ptr<Stream>> streams;
    for (int index = 0; index < K_STREAMS; ++index)
    {
        streams.push_back(context->create_stream().value());
        ASSERT_EQ(cooperation->launch(*streams.back(), launch), Status::Ok);
    }
    for (const std::unique_ptr<Stream>& stream : streams)
    {
        ASSERT_EQ(stream->synchronise(), Status::Ok);
    }
    EXPECT_EQ(arrived, K_GROUPS * K_STREAMS);
}

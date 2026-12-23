/**************************************************************************/
/* test_usm_heap.cpp                                                      */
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
 * @file test_usm_heap.cpp
 * @brief Tests when memory is allocated and when it is freed.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#include <SushiSYCL/usm/usm_heap.hpp>

#include <gtest/gtest.h>

#include <memory>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/submission/stream_commands.hpp>

#include "counting_context.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Makes @p queue fail; its stream refuses a launch.
    void fail(InOrderQueue& queue)
    {
        const KernelLaunch launch;
        ASSERT_EQ(queue.issue(LaunchCommand{launch}), Status::BackendFailure);
    }
} // namespace

TEST(Small_UsmHeap, FreesAtOnceWithoutAQueue)
{
    CountingContext context;
    UsmHeap heap(context);
    void* const pointer = heap.allocate(MemoryKind::Shared, 8, 0).value();
    EXPECT_EQ(heap.describe(pointer)->base, pointer);
    EXPECT_EQ(heap.release(pointer), Status::Ok);
    EXPECT_EQ(context.counts.live, 0);
}

TEST(Small_UsmHeap, TakesNullForNothing)
{
    CountingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    EXPECT_EQ(heap.release(nullptr), Status::Ok);
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Host, nullptr), Status::Ok);
    EXPECT_EQ(queue->issued(), 0U);
    EXPECT_EQ(context.counts.live, 0);
}

TEST(Small_UsmHeap, FreesOnAQueueOnceTheQueueHasPassed)
{
    CountingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    heap.collect();
    EXPECT_EQ(context.counts.live, 1);
    context.counts.is_reached = true;
    heap.collect();
    EXPECT_EQ(context.counts.live, 0);
}

TEST(Small_UsmHeap, FreesWhatTheQueuesLeftBeforeItAllocates)
{
    CountingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Host, 8, 0).value();
    ASSERT_EQ(heap.release_on(*queue, MemoryKind::Host, pointer), Status::Ok);
    context.counts.is_reached = true;
    context.counts.most_live = 1;
    EXPECT_TRUE(heap.allocate(MemoryKind::Host, 8, 0));
    EXPECT_EQ(context.counts.waits, 0);
}

TEST(Small_UsmHeap, WaitsForTheQueuesWhenMemoryRunsOut)
{
    CountingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    context.counts.most_live = 1;
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    ASSERT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    EXPECT_TRUE(heap.allocate(MemoryKind::Device, 8, 0));
    EXPECT_EQ(context.counts.waits, 1);
}

TEST(Small_UsmHeap, SaysThatMemoryHasRunOut)
{
    CountingContext context;
    UsmHeap heap(context);
    context.counts.most_live = 0;
    EXPECT_EQ(heap.allocate(MemoryKind::Device, 8, 0).status(), Status::OutOfDeviceMemory);
}

TEST(Small_UsmHeap, FailsTheQueueWhoseMemoryRunsOut)
{
    CountingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    context.counts.most_live = 0;
    EXPECT_EQ(heap.allocate_on(*queue, MemoryKind::Device, 8, 0).status(),
              Status::OutOfDeviceMemory);
    EXPECT_EQ(queue->finish(), Status::OutOfDeviceMemory);
}

TEST(Small_UsmHeap, AllocatesNothingOnAQueueThatHasFailed)
{
    CountingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    fail(*queue);
    EXPECT_EQ(heap.allocate_on(*queue, MemoryKind::Device, 8, 0).status(), Status::BackendFailure);
    EXPECT_EQ(context.counts.live, 0);
}

TEST(Small_UsmHeap, FreesOnAQueueThatHasFailed)
{
    CountingContext context(true);
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    fail(*queue);
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    EXPECT_EQ(context.counts.ordered, 0);
}

TEST(Small_UsmHeap, LeavesDeviceMemoryToAStreamThatOrdersIt)
{
    CountingContext context(true);
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    ASSERT_TRUE(heap.allocate_on(*queue, MemoryKind::Device, 8, 0));
    ASSERT_TRUE(heap.allocate_on(*queue, MemoryKind::Host, 8, 0));
    EXPECT_EQ(context.counts.ordered, 1);
    EXPECT_EQ(context.counts.live, 1);
}

TEST(Small_UsmHeap, WaitsForTheQueueWhenItGetsNoMark)
{
    const SushiLog::LogCapture capture;
    CountingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    context.counts.makes_markers = false;
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    EXPECT_EQ(context.counts.live, 0);
    EXPECT_EQ(context.counts.waits, 1);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_UsmHeap, EndsOnlyAfterTheFreesStillToCome)
{
    CountingContext context;
    const auto queue = queue_of(context);
    {
        UsmHeap heap(context);
        void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
        ASSERT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    }
    EXPECT_EQ(context.counts.live, 0);
}

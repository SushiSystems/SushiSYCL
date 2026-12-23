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

#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/submission/host_point.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/owed_point.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

#include "counting_ordered_memory.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::RecordingContext;

namespace
{
    /// @brief Returns an untimed queue of @p context.
    std::unique_ptr<InOrderQueue> queue_of(RecordingContext& context)
    {
        return InOrderQueue::create(context, 1, MarkerTiming::Untimed).value();
    }

    /// @brief Makes @p queue of @p context fail.
    void fail(RecordingContext& context, InOrderQueue& queue)
    {
        context.recording().answers = {Status::BackendFailure};
        ASSERT_EQ(queue.issue(CopyCommand{nullptr, nullptr, 1}), Status::BackendFailure);
    }
} // namespace

TEST(Small_UsmHeap, FreesAtOnceWithoutAQueue)
{
    RecordingContext context;
    UsmHeap heap(context);
    void* const pointer = heap.allocate(MemoryKind::Shared, 8, 0).value();
    EXPECT_EQ(heap.describe(pointer)->base, pointer);
    EXPECT_EQ(heap.release(pointer), Status::Ok);
    EXPECT_EQ(context.memory().live(), 0U);
}

TEST(Small_UsmHeap, TakesNullForNothing)
{
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    EXPECT_EQ(heap.release(nullptr), Status::Ok);
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Host, nullptr), Status::Ok);
    EXPECT_EQ(queue->issued(), 0U);
}

TEST(Small_UsmHeap, FreesOnAQueueOnceTheQueueHasPassed)
{
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    heap.collect();
    EXPECT_EQ(context.memory().live(), 1U);
    context.recording().is_reached = true;
    heap.collect();
    EXPECT_EQ(context.memory().live(), 0U);
}

TEST(Small_UsmHeap, FreesWhatTheQueuesLeftBeforeItAllocates)
{
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Host, 8, 0).value();
    ASSERT_EQ(heap.release_on(*queue, MemoryKind::Host, pointer), Status::Ok);
    context.recording().is_reached = true;
    context.recording().most_allocations = 1;
    EXPECT_TRUE(heap.allocate(MemoryKind::Host, 8, 0));
    EXPECT_EQ(context.recording().waits, 0);
}

TEST(Small_UsmHeap, WaitsForTheQueuesWhenMemoryRunsOut)
{
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    context.recording().most_allocations = 1;
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    ASSERT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    EXPECT_TRUE(heap.allocate(MemoryKind::Device, 8, 0));
    EXPECT_EQ(context.recording().waits, 1);
}

TEST(Small_UsmHeap, SaysThatMemoryHasRunOut)
{
    RecordingContext context;
    UsmHeap heap(context);
    context.recording().most_allocations = 0;
    EXPECT_EQ(heap.allocate(MemoryKind::Device, 8, 0).status(), Status::OutOfDeviceMemory);
}

TEST(Small_UsmHeap, FailsTheQueueWhoseMemoryRunsOut)
{
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    context.recording().most_allocations = 0;
    EXPECT_EQ(heap.allocate_on(*queue, MemoryKind::Device, 8, 0).status(),
              Status::OutOfDeviceMemory);
    EXPECT_EQ(queue->finish(), Status::OutOfDeviceMemory);
}

TEST(Small_UsmHeap, AllocatesNothingOnAQueueThatHasFailed)
{
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    fail(context, *queue);
    EXPECT_EQ(heap.allocate_on(*queue, MemoryKind::Device, 8, 0).status(), Status::BackendFailure);
    EXPECT_EQ(context.memory().live(), 0U);
}

TEST(Small_UsmHeap, FreesOnAQueueThatHasFailed)
{
    RecordingContext context;
    CountingOrderedMemory ordered;
    context.offer<OrderedMemoryCapability>(ordered);
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    fail(context, *queue);
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    EXPECT_EQ(ordered.live(), 0);
}

TEST(Small_UsmHeap, LeavesDeviceMemoryToAStreamThatOrdersIt)
{
    RecordingContext context;
    CountingOrderedMemory ordered;
    context.offer<OrderedMemoryCapability>(ordered);
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    ASSERT_TRUE(heap.allocate_on(*queue, MemoryKind::Device, 8, 0));
    ASSERT_TRUE(heap.allocate_on(*queue, MemoryKind::Host, 8, 0));
    EXPECT_EQ(ordered.live(), 1);
    EXPECT_EQ(context.memory().live(), 1U);
}

TEST(Small_UsmHeap, WaitsForTheQueueWhenItGetsNoMark)
{
    const SushiLog::LogCapture capture;
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    context.recording().marker_creation = Status::OutOfHostMemory;
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    EXPECT_EQ(context.memory().live(), 0U);
    EXPECT_EQ(context.recording().synchronisations, 1);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_UsmHeap, EndsOnlyAfterTheFreesStillToCome)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    {
        UsmHeap heap(context);
        void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
        ASSERT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    }
    EXPECT_EQ(context.memory().live(), 0U);
}

TEST(Small_UsmHeap, KeepsWhatAHeldQueueStillUsesWhenMemoryRunsOut)
{
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    HostPoint point = HostPoint::create({}).value();
    queue->after(point.mark());
    context.recording().most_allocations = 1;
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    ASSERT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
    EXPECT_EQ(heap.allocate(MemoryKind::Device, 8, 0).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(context.memory().live(), 1U);
    point.reach(Status::Ok);
    EXPECT_TRUE(heap.allocate(MemoryKind::Device, 8, 0));
}

TEST(Small_UsmHeap, FreesNothingInAHostTaskItsQueueWaitsFor)
{
    RecordingContext context;
    UsmHeap heap(context);
    const auto queue = queue_of(context);
    HostPoint point = HostPoint::create({}).value();
    queue->after(point.mark());
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Device, 8, 0).value();
    context.recording().marker_creation = Status::OutOfHostMemory;
    {
        const OwedPoint owed(point.mark());
        EXPECT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::SelfWait);
    }
    EXPECT_EQ(context.memory().live(), 1U);
    point.reach(Status::Ok);
    EXPECT_EQ(heap.release_on(*queue, MemoryKind::Device, pointer), Status::Ok);
}

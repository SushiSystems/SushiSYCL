/**************************************************************************/
/* test_queue_scratch.cpp                                                 */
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
 * @file test_queue_scratch.cpp
 * @brief Tests the memory the kernels of one queue share.
 * @author Mustafa Garip
 * @see tests/runtime/usm/README.md
 */

#include <SushiSYCL/usm/queue_scratch.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>

#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

/// @brief Holds the scratch memory of one queue over a recording.
class Small_QueueScratch : public testing::Test
{
    protected:
        SushiSYCL::RecordingBackend::RecordingContext context_;
        UsmHeap heap_{context_};
        std::unique_ptr<InOrderQueue> queue_ =
            InOrderQueue::create(context_, 1, MarkerTiming::Untimed).value();
};

TEST_F(Small_QueueScratch, AllocatesNothingUntilAKernelAsks)
{
    QueueScratch scratch(heap_, *queue_);
    const ScratchBlock block = scratch.reserve(0, 0).value();
    EXPECT_EQ(block.counters, nullptr);
    EXPECT_EQ(block.bytes, nullptr);
    EXPECT_EQ(queue_->issued(), 0U);
}

TEST_F(Small_QueueScratch, ClearsTheCountersAndAlignsTheBytes)
{
    QueueScratch scratch(heap_, *queue_);
    const ScratchBlock block = scratch.reserve(17, 100).value();
    EXPECT_EQ(context_.recording().calls.back(), "set 17");
    const auto counters = reinterpret_cast<std::uintptr_t>(block.counters);
    const auto bytes = reinterpret_cast<std::uintptr_t>(block.bytes);
    EXPECT_EQ(bytes % 64, 0U);
    EXPECT_GE(bytes, counters + 17 * sizeof(std::uint32_t));
}

TEST_F(Small_QueueScratch, StaysWhereItIsWhileItIsLargeEnough)
{
    QueueScratch scratch(heap_, *queue_);
    const ScratchBlock first = scratch.reserve(10, 1000).value();
    const std::uint64_t issued = queue_->issued();
    const ScratchBlock second = scratch.reserve(3, 400).value();
    EXPECT_EQ(first.counters, second.counters);
    EXPECT_EQ(first.bytes, second.bytes);
    EXPECT_EQ(queue_->issued(), issued);
}

TEST_F(Small_QueueScratch, FreesTheSmallerMemoryBehindTheKernelsThatUseIt)
{
    QueueScratch scratch(heap_, *queue_);
    ASSERT_TRUE(scratch.reserve(1, 64));
    ASSERT_TRUE(scratch.reserve(1, 6400));
    heap_.collect();
    EXPECT_EQ(context_.memory().live(), 2U);
    context_.recording().is_reached = true;
    heap_.collect();
    EXPECT_EQ(context_.memory().live(), 1U);
}

TEST_F(Small_QueueScratch, FailsWhenMemoryRunsOutAndKeepsWhatItHas)
{
    QueueScratch scratch(heap_, *queue_);
    const ScratchBlock first = scratch.reserve(1, 64).value();
    context_.recording().most_allocations = 1;
    EXPECT_EQ(scratch.reserve(1, 6400).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(scratch.reserve(1, 64).value().bytes, first.bytes);
}

TEST_F(Small_QueueScratch, FreesItsMemoryAtItsEnd)
{
    context_.recording().is_reached = true;
    {
        QueueScratch scratch(heap_, *queue_);
        ASSERT_TRUE(scratch.reserve(1, 64));
    }
    heap_.collect();
    EXPECT_EQ(context_.memory().live(), 0U);
}

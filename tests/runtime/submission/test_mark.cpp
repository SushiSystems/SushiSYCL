/**************************************************************************/
/* test_mark.cpp                                                          */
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
 * @file test_mark.cpp
 * @brief Tests what a mark says and how long its marker and its queue live.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/mark.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

#include "recorded_queue.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

using Calls = std::vector<std::string>;

TEST(Small_Mark, IsRecordedBehindTheCommandsBeforeIt)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark mark = queue->mark().value();
    EXPECT_EQ(mark.sequence(), 1U);
    EXPECT_EQ(context.recording().calls, (Calls{"copy 4", "record 1"}));
}

TEST(Small_Mark, AnswersAsItsMarkerDoes)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark mark = queue->mark().value();
    EXPECT_FALSE(mark.is_reached().value());
    context.recording().is_reached = true;
    EXPECT_TRUE(mark.is_reached().value());
}

TEST(Small_Mark, ReportsTheFailureOfACommandBeforeIt)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().answers = {Status::OutOfDeviceMemory};
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::OutOfDeviceMemory);
    const Mark mark = queue->mark().value();
    EXPECT_EQ(mark.status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(mark.wait(), Status::OutOfDeviceMemory);
}

TEST(Small_Mark, LeavesOutTheFailureOfACommandBehindIt)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark mark = queue->mark().value();
    context.recording().answers = {Status::OutOfDeviceMemory};
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::OutOfDeviceMemory);
    EXPECT_EQ(mark.wait(), Status::Ok);
}

TEST(Small_Mark, HandsTheFailureOfItsMarkerToTheQueue)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark mark = queue->mark().value();
    context.recording().marker = Status::KernelFault;
    EXPECT_EQ(mark.is_reached().status(), Status::KernelFault);
    EXPECT_EQ(queue->status(), Status::KernelFault);
}

TEST(Small_Mark, AsksItsMarkerNoMoreOnceTheQueueHasDrained)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark mark = queue->mark().value();
    ASSERT_EQ(queue->finish(), Status::Ok);
    EXPECT_TRUE(mark.is_reached().value());
    EXPECT_EQ(mark.wait(), Status::Ok);
    EXPECT_EQ(context.recording().questions, 0);
    EXPECT_EQ(context.recording().waits, 0);
}

TEST(Small_Mark, AnswersForTheMarksBeforeItOnceItIsReached)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark earlier = queue->mark().value();
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark later = queue->mark().value();
    ASSERT_EQ(later.wait(), Status::Ok);
    EXPECT_TRUE(earlier.is_reached().value());
    EXPECT_EQ(context.recording().questions, 0);
}

TEST(Small_Mark, AnswersAfterItsQueueIsGone)
{
    RecordingContext context;
    auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    std::optional<Mark> mark = queue->mark().value();
    const Mark copy = *mark;
    queue.reset();
    mark.reset();
    EXPECT_TRUE(copy.is_reached().value());
    EXPECT_EQ(copy.wait(), Status::Ok);
}

TEST(Small_Mark, ReportsAFailureItsQueueFindsAtItsEnd)
{
    RecordingContext context;
    auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark mark = queue->mark().value();
    context.recording().end = Status::OutOfDeviceMemory;
    queue.reset();
    EXPECT_EQ(mark.wait(), Status::OutOfDeviceMemory);
}

TEST(Small_Mark, NamesTheOtherPointOnceAssigned)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    Mark mark = queue->mark().value();
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark later = queue->mark().value();
    mark = later;
    EXPECT_EQ(mark.sequence(), 1U);
    Mark moved = std::move(mark);
    mark = std::move(moved);
    EXPECT_EQ(mark.sequence(), 1U);
}

TEST(Small_Mark, LeavesItsMarkerToTheNextOne)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().is_reached = true;
    for (int round = 0; round < 3; ++round)
    {
        ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
        ASSERT_TRUE(queue->mark());
    }
    EXPECT_EQ(context.recording().markers, 1);
}

TEST(Small_Mark, LeavesNoMarkerToTheNextOneBeforeItsPointIsReached)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    ASSERT_TRUE(queue->mark());
    ASSERT_TRUE(queue->mark());
    EXPECT_EQ(context.recording().markers, 2);
}

TEST(Small_Mark, GivesTheTimeBetweenTheMarkers)
{
    RecordingContext context;
    const auto queue = queue_of(context, 1, MarkerTiming::Timed);
    const Mark first = queue->mark().value();
    const Mark second = queue->mark().value();
    EXPECT_EQ(second.elapsed_since(first).value(), std::chrono::nanoseconds(1));
}

TEST(Small_Mark, GivesTheTimeOfItsMarker)
{
    RecordingContext context;
    const auto queue = queue_of(context, 1, MarkerTiming::Timed);
    const Mark first = queue->mark().value();
    const Mark second = queue->mark().value();
    EXPECT_EQ(first.reached_at().value().time_since_epoch(), std::chrono::nanoseconds(1));
    EXPECT_EQ(second.reached_at().value().time_since_epoch(), std::chrono::nanoseconds(2));
}

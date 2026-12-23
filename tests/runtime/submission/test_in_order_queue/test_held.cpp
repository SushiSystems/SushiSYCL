/**************************************************************************/
/* test_held.cpp                                                          */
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
 * @file test_held.cpp
 * @brief Tests a queue behind points that are not issued yet.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#include <SushiSYCL/submission/in_order_queue.hpp>

#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/submission/stream_commands.hpp>

#include "needed_set.hpp"
#include "open_points.hpp"
#include "recorded_queue.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

using Calls = std::vector<std::string>;

TEST(Small_InOrderQueueHeld, GivesItsCommandsInOrderOnceThePointIsReached)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    ASSERT_EQ(queue->issue(CopyCommand{nullptr, nullptr, 1}), Status::Ok);
    queue->after(point.mark());
    EXPECT_EQ(queue->issue(CopyCommand{nullptr, nullptr, 2}), Status::Ok);
    EXPECT_EQ(queue->issue(SetCommand{nullptr, {}, 3}), Status::Ok);
    EXPECT_TRUE(queue->is_held());
    EXPECT_EQ(context.recording().calls, Calls{"copy 1"});
    point.reach(Status::Ok);
    EXPECT_FALSE(queue->is_held());
    EXPECT_EQ(queue->issue(CopyCommand{nullptr, nullptr, 4}), Status::Ok);
    EXPECT_EQ(context.recording().calls, (Calls{"copy 1", "copy 2", "set 3", "copy 4"}));
}

TEST(Small_InOrderQueueHeld, GoesOnThroughALongChainOfQueuesWithoutADeepStack)
{
    constexpr int K_ROUNDS = 4000;
    RecordingContext context;
    const auto one = queue_of(context);
    const auto other = queue_of(context);
    HostPoint point = open_point();
    one->after(point.mark());
    for (int round = 0; round < K_ROUNDS; ++round)
    {
        other->after(one->mark().value());
        one->after(other->mark().value());
    }
    point.reach(Status::Ok);
    EXPECT_FALSE(one->is_held());
    EXPECT_FALSE(other->is_held());
    EXPECT_EQ(context.recording().markers, 2 * K_ROUNDS);
}

TEST(Small_InOrderQueueHeld, KeepsWhatTheCommandsPointedTo)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    queue->after(point.mark());
    {
        std::optional<StridedCopy> copy(std::in_place);
        copy->row_count = 6;
        std::optional<KernelLaunch> launch(std::in_place);
        launch->global_range = {1, 1, 7};
        ASSERT_EQ(queue->issue(StridedCopyCommand{*copy}), Status::Ok);
        ASSERT_EQ(queue->issue(LaunchCommand{*launch}), Status::Ok);
        copy->row_count = 0;
        launch->global_range = {};
    }
    point.reach(Status::Ok);
    EXPECT_EQ(context.recording().calls, (Calls{"copy rows 6", "launch 7"}));
}

TEST(Small_InOrderQueueHeld, IssuesAMarkInItsTurn)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    queue->after(point.mark());
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark mark = queue->mark().value();
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    context.recording().is_reached = true;
    EXPECT_FALSE(mark.is_issued());
    EXPECT_FALSE(mark.is_reached().value());
    point.reach(Status::Ok);
    EXPECT_TRUE(mark.is_issued());
    EXPECT_TRUE(mark.is_reached().value());
    EXPECT_EQ(context.recording().calls, (Calls{"copy 4", "record 1", "copy 4"}));
}

TEST(Small_InOrderQueueHeld, HoldsTheQueuesBehindIt)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    HostPoint point = open_point();
    upstream->after(point.mark());
    queue->after(upstream->mark().value());
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    EXPECT_TRUE(second.recording().calls.empty());
    point.reach(Status::Ok);
    EXPECT_EQ(first.recording().calls, Calls{"record 1"});
    EXPECT_EQ(second.recording().calls, (Calls{"wait for 1", "copy 4"}));
}

TEST(Small_InOrderQueueHeld, SkipsCommandsBehindAPointWithAFailure)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    queue->after(point.mark());
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    ASSERT_EQ(queue->issue(NeededSet{}), Status::Ok);
    const Mark mark = queue->mark().value();
    point.reach(Status::HostTaskFailed);
    EXPECT_EQ(context.recording().calls, (Calls{"set 1", "record 1"}));
    EXPECT_EQ(mark.status(), Status::HostTaskFailed);
    EXPECT_EQ(queue->take_failure(), Status::HostTaskFailed);
    EXPECT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
}

TEST(Small_InOrderQueueHeld, SkipsHeldCommandsOfAFailureThatWasTaken)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint first = open_point();
    HostPoint second = open_point();
    queue->after(first.mark());
    queue->after(second.mark());
    ASSERT_EQ(queue->issue(CopyCommand{nullptr, nullptr, 1}), Status::Ok);
    first.reach(Status::HostTaskFailed);
    ASSERT_EQ(queue->take_failure(), Status::HostTaskFailed);
    ASSERT_EQ(queue->issue(CopyCommand{nullptr, nullptr, 2}), Status::Ok);
    second.reach(Status::Ok);
    EXPECT_EQ(context.recording().calls, Calls{"copy 2"});
}

TEST(Small_InOrderQueueHeld, LetsACommandPassThatTheHeldOnesDoNotKnow)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    queue->after(point.mark());
    ASSERT_EQ(queue->issue(CopyCommand{nullptr, nullptr, 1}), Status::Ok);
    EXPECT_EQ(queue->issue_now(CopyCommand{nullptr, nullptr, 2}), Status::Ok);
    EXPECT_EQ(context.recording().calls, Calls{"copy 2"});
    point.reach(Status::Ok);
    EXPECT_EQ(context.recording().calls, (Calls{"copy 2", "copy 1"}));
}

TEST(Small_InOrderQueueHeld, WaitsItselfForAMarkItsStreamDoesNotRecord)
{
    const SushiLog::LogCapture capture;
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    queue->after(point.mark());
    const Mark mark = queue->mark().value();
    context.recording().answers = {Status::OutOfHostMemory};
    point.reach(Status::Ok);
    EXPECT_EQ(context.recording().synchronisations, 1);
    EXPECT_TRUE(mark.is_reached().value());
    EXPECT_EQ(mark.wait(), Status::Ok);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_InOrderQueueHeld, TakesAPointAsReachedThatTheHostHasReached)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    point.reach(Status::OutOfHostMemory);
    queue->after(point.mark());
    EXPECT_FALSE(queue->is_held());
    EXPECT_EQ(queue->status(), Status::OutOfHostMemory);
    EXPECT_TRUE(context.recording().calls.empty());
}

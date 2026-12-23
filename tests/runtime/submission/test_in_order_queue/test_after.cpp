/**************************************************************************/
/* test_after.cpp                                                         */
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
 * @file test_after.cpp
 * @brief Tests how a queue goes on behind the mark of another one.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/in_order_queue.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/submission/stream_commands.hpp>

#include "recorded_queue.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

using Calls = std::vector<std::string>;

namespace
{
    /// @brief Returns a mark of @p queue behind one more command.
    Mark mark_behind_a_command(InOrderQueue& queue)
    {
        static_cast<void>(queue.issue(K_SOME_COMMAND));
        return queue.mark().value();
    }
} // namespace

TEST(Small_InOrderQueueAfter, HoldsTheStreamWithoutBlockingTheCaller)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    queue->after(mark_behind_a_command(*upstream));
    EXPECT_EQ(second.recording().calls, Calls{"wait for 1"});
    EXPECT_EQ(first.recording().waits, 0);
}

TEST(Small_InOrderQueueAfter, CountsTheWaitAmongTheCommandsBeforeItsNextMark)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    queue->after(mark_behind_a_command(*upstream));
    const Mark mark = queue->mark().value();
    EXPECT_FALSE(mark.is_reached().value());
}

TEST(Small_InOrderQueueAfter, GivesNoWaitForAMarkOfItsOwn)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    queue->after(mark_behind_a_command(*queue));
    EXPECT_EQ(context.recording().calls, (Calls{"copy 4", "record 1"}));
}

TEST(Small_InOrderQueueAfter, GivesNoWaitForAMarkTheOtherQueueHasPassed)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    const Mark mark = mark_behind_a_command(*upstream);
    ASSERT_EQ(upstream->finish(), Status::Ok);
    queue->after(mark);
    EXPECT_TRUE(second.recording().calls.empty());
}

TEST(Small_InOrderQueueAfter, SkipsCommandsBehindAFailureOfTheOtherQueue)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    const Mark before = mark_behind_a_command(*queue);
    first.recording().answers = {Status::OutOfDeviceMemory};
    queue->after(mark_behind_a_command(*upstream));
    EXPECT_EQ(queue->issue(K_SOME_COMMAND), Status::OutOfDeviceMemory);
    EXPECT_EQ(before.status(), Status::Ok);
    EXPECT_EQ(queue->finish(), Status::OutOfDeviceMemory);
    EXPECT_EQ(upstream->finish(), Status::OutOfDeviceMemory);
}

TEST(Small_InOrderQueueAfter, LeavesOutAFailureFromBehindTheMark)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    queue->after(mark_behind_a_command(*upstream));
    first.recording().answers = {Status::OutOfDeviceMemory};
    ASSERT_EQ(upstream->issue(K_SOME_COMMAND), Status::OutOfDeviceMemory);
    EXPECT_EQ(queue->finish(), Status::Ok);
}

TEST(Small_InOrderQueueAfter, HandsOverAFailureTheOtherQueueFindsLater)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    queue->after(mark_behind_a_command(*upstream));
    first.recording().end = Status::OutOfDeviceMemory;
    ASSERT_EQ(upstream->finish(), Status::OutOfDeviceMemory);
    EXPECT_EQ(queue->status(), Status::Ok);
    EXPECT_EQ(queue->finish(), Status::OutOfDeviceMemory);
}

TEST(Small_InOrderQueueAfter, HandsOverTheFailureOfAQueueThatIsGone)
{
    RecordingContext first;
    RecordingContext second;
    auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    queue->after(mark_behind_a_command(*upstream));
    first.recording().end = Status::OutOfDeviceMemory;
    ASSERT_EQ(upstream->finish(), Status::OutOfDeviceMemory);
    upstream.reset();
    EXPECT_EQ(queue->finish(), Status::OutOfDeviceMemory);
}

TEST(Small_InOrderQueueAfter, TakesTheFailuresOfRunsThatHaveEnded)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    const Mark failing = mark_behind_a_command(*upstream);
    queue->after(failing);
    first.recording().end = Status::OutOfDeviceMemory;
    ASSERT_EQ(upstream->finish(), Status::OutOfDeviceMemory);
    queue->after(mark_behind_a_command(*upstream));
    EXPECT_EQ(queue->status(), Status::OutOfDeviceMemory);
}

TEST(Small_InOrderQueueAfter, PassesAFailureAlongAChain)
{
    RecordingContext contexts[3];
    const auto first = queue_of(contexts[0]);
    const auto second = queue_of(contexts[1]);
    const auto third = queue_of(contexts[2]);
    contexts[0].recording().answers = {Status::BackendFailure};
    second->after(mark_behind_a_command(*first));
    third->after(mark_behind_a_command(*second));
    EXPECT_EQ(third->finish(), Status::BackendFailure);
}

TEST(Small_InOrderQueueAfter, WaitsItselfForAMarkOfAnotherBackend)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first, 1);
    const auto queue = queue_of(second, 2);
    queue->after(mark_behind_a_command(*upstream));
    EXPECT_TRUE(second.recording().calls.empty());
    EXPECT_EQ(first.recording().waits, 1);
}

TEST(Small_InOrderQueueAfter, WaitsItselfWhenTheStreamCannot)
{
    const SushiLog::LogCapture capture;
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    second.recording().answers = {Status::OutOfHostMemory};
    queue->after(mark_behind_a_command(*upstream));
    EXPECT_EQ(first.recording().waits, 1);
    EXPECT_EQ(queue->status(), Status::Ok);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_InOrderQueueAfter, SettlesForTheFailuresKnownByNowWithoutWaiting)
{
    RecordingContext first;
    RecordingContext second;
    const auto upstream = queue_of(first);
    const auto queue = queue_of(second);
    queue->after(mark_behind_a_command(*upstream));
    EXPECT_EQ(queue->settle(), Status::Ok);
    first.recording().end = Status::OutOfDeviceMemory;
    ASSERT_EQ(upstream->finish(), Status::OutOfDeviceMemory);
    EXPECT_EQ(queue->settle(), Status::OutOfDeviceMemory);
    EXPECT_EQ(queue->status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(second.recording().synchronisations, 0);
}

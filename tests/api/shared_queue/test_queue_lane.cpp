/**************************************************************************/
/* test_queue_lane.cpp                                                    */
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
 * @file test_queue_lane.cpp
 * @brief Tests when a lane marks a command and which failure it hands over.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/queue_lane.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

using SushiSYCL::Status;
using SushiSYCL::Api::QueueLane;
using SushiSYCL::RecordingBackend::RecordingContext;
using SushiSYCL::Runtime::InOrderQueue;

namespace
{
    /// @brief Returns a lane over a new stream of @p context.
    QueueLane lane_of(RecordingContext& context)
    {
        return QueueLane(
            InOrderQueue::create(context, 1, SushiSYCL::Runtime::MarkerTiming::Untimed).value());
    }

    /// @brief Issues a command and returns its number.
    std::uint64_t issue_on(QueueLane& lane)
    {
        static_cast<void>(lane.queue().issue(SushiSYCL::Runtime::CopyCommand{nullptr, nullptr, 4}));
        return lane.queue().issued();
    }
} // namespace

TEST(Small_QueueLane, MarksACommandOnlyWhenItIsAskedFor)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    const std::uint64_t command = issue_on(lane);
    EXPECT_EQ(context.recording().markers, 0);
    EXPECT_EQ(lane.mark_behind(command)->sequence(), command);
    EXPECT_EQ(context.recording().markers, 1);
}

TEST(Small_QueueLane, UsesAMarkBehindALaterCommandAgain)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    const std::uint64_t first = issue_on(lane);
    const std::uint64_t second = issue_on(lane);
    ASSERT_TRUE(lane.mark_behind(second));
    EXPECT_EQ(lane.mark_behind(first)->sequence(), second);
    EXPECT_EQ(context.recording().markers, 1);
}

TEST(Small_QueueLane, HasNoMarkForACommandThatHasEnded)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    const std::uint64_t command = issue_on(lane);
    ASSERT_EQ(lane.queue().finish(), Status::Ok);
    EXPECT_FALSE(lane.mark_behind(command));
}

TEST(Small_QueueLane, WaitsItselfWhenThereIsNoMarker)
{
    const SushiLog::LogCapture capture;
    RecordingContext context;
    QueueLane lane = lane_of(context);
    const std::uint64_t command = issue_on(lane);
    context.recording().marker_creation = Status::OutOfHostMemory;
    EXPECT_FALSE(lane.mark_behind(command));
    EXPECT_EQ(context.recording().synchronisations, 1);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_QueueLane, HandsAFailureOverOnceAndTakesCommandsAgain)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    context.recording().answers = {Status::BackendFailure};
    static_cast<void>(issue_on(lane));
    EXPECT_EQ(lane.take_failure(), Status::BackendFailure);
    EXPECT_EQ(lane.take_failure(), Status::Ok);
    EXPECT_EQ(lane.queue().status(), Status::Ok);
}

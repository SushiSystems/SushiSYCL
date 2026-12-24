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
#include <SushiSYCL/submission/host_point.hpp>
#include <SushiSYCL/submission/mark.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

using SushiSYCL::Status;
using SushiSYCL::Api::QueueLane;
using SushiSYCL::RecordingBackend::RecordingContext;
using SushiSYCL::Runtime::HostPoint;
using SushiSYCL::Runtime::InOrderQueue;
using SushiSYCL::Runtime::Mark;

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
    EXPECT_EQ(lane.mark_behind(command).value()->sequence(), command);
    EXPECT_EQ(context.recording().markers, 1);
}

TEST(Small_QueueLane, UsesAMarkBehindALaterCommandAgain)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    const std::uint64_t first = issue_on(lane);
    const std::uint64_t second = issue_on(lane);
    ASSERT_TRUE(lane.mark_behind(second).value());
    EXPECT_EQ(lane.mark_behind(first).value()->sequence(), second);
    EXPECT_EQ(context.recording().markers, 1);
}

TEST(Small_QueueLane, HasNoMarkForACommandThatHasEnded)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    const std::uint64_t command = issue_on(lane);
    ASSERT_EQ(lane.queue().finish(), Status::Ok);
    EXPECT_FALSE(lane.mark_behind(command).value());
}

TEST(Small_QueueLane, WaitsItselfWhenThereIsNoMarker)
{
    const SushiLog::LogCapture capture;
    RecordingContext context;
    QueueLane lane = lane_of(context);
    const std::uint64_t command = issue_on(lane);
    context.recording().marker_creation = Status::OutOfHostMemory;
    EXPECT_FALSE(lane.mark_behind(command).value());
    EXPECT_EQ(context.recording().synchronisations, 1);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_QueueLane, SaysWhyItMarksNothingWhileTheHostHoldsIt)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    HostPoint point = HostPoint::create({}).value();
    ASSERT_EQ(lane.put_behind(point.mark()), Status::Ok);
    const std::uint64_t command = issue_on(lane);
    context.recording().marker_creation = Status::OutOfHostMemory;
    EXPECT_EQ(lane.mark_behind(command).status(), Status::OutOfHostMemory);
    EXPECT_EQ(context.recording().synchronisations, 0);
    point.reach(Status::Ok);
}

TEST(Small_QueueLane, NamesACommandBeforeAPointByAMarkBeforeIt)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    HostPoint first = HostPoint::create({}).value();
    HostPoint second = HostPoint::create({}).value();
    const std::uint64_t before = issue_on(lane);
    ASSERT_EQ(lane.put_behind(first.mark()), Status::Ok);
    const std::uint64_t between = issue_on(lane);
    ASSERT_EQ(lane.put_behind(second.mark()), Status::Ok);
    static_cast<void>(issue_on(lane));
    const std::optional<Mark> of_before = lane.mark_behind(before).value();
    const std::optional<Mark> of_between = lane.mark_behind(between).value();
    EXPECT_TRUE(of_before->is_issued());
    EXPECT_FALSE(of_between->is_issued());
    first.reach(Status::Ok);
    EXPECT_TRUE(of_between->is_issued());
    second.reach(Status::Ok);
}

TEST(Small_QueueLane, ForgetsAMarkWithAFailureThatWasTaken)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    context.recording().answers = {Status::BackendFailure};
    const std::uint64_t command = issue_on(lane);
    EXPECT_EQ(lane.mark_behind(command).value()->status(), Status::BackendFailure);
    ASSERT_EQ(lane.queue().take_failure(), Status::BackendFailure);
    EXPECT_EQ(lane.mark_behind(command).value()->status(), Status::Ok);
}

TEST(Small_QueueLane, IsOpenBehindABarrierButNotBehindAnotherPointOfTheHost)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    HostPoint barrier = HostPoint::create({}).value();
    HostPoint other = HostPoint::create({}).value();
    EXPECT_TRUE(lane.is_open());
    ASSERT_EQ(lane.put_behind_barrier(1, barrier.mark()), Status::Ok);
    EXPECT_TRUE(lane.queue().is_held());
    EXPECT_TRUE(lane.is_open());
    EXPECT_EQ(lane.barrier(), 1U);
    ASSERT_EQ(lane.put_behind(other.mark()), Status::Ok);
    EXPECT_FALSE(lane.is_open());
    barrier.reach(Status::Ok);
    other.reach(Status::Ok);
    EXPECT_TRUE(lane.is_open());
}

TEST(Small_QueueLane, IsOpenBehindABarrierOfItsOwnThatWaits)
{
    RecordingContext context;
    QueueLane lane = lane_of(context);
    HostPoint point = HostPoint::create({}).value();
    ASSERT_EQ(lane.put_behind(point.mark()), Status::Ok);
    EXPECT_FALSE(lane.is_open());
    static_cast<void>(issue_on(lane));
    lane.note_barrier(1);
    EXPECT_TRUE(lane.is_open());
    point.reach(Status::Ok);
}

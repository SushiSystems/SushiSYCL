/**************************************************************************/
/* test_recording.cpp                                                     */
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
 * @file test_recording.cpp
 * @brief Tests who gets the commands of a queue and what is refused meanwhile.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include <gtest/gtest.h>

#include <memory>

#include <SushiSYCL/event_tickets/recorded_ticket.hpp>
#include <SushiSYCL/graph_recording/open_graph.hpp>
#include <SushiSYCL/graph_recording/queue_recorder.hpp>

#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns a recorder into a graph of its own.
    std::shared_ptr<QueueRecorder> new_recorder()
    {
        return std::make_shared<QueueRecorder>(std::make_shared<OpenGraph>(), RecordedOrder::Chain);
    }
} // namespace

TEST(Small_SharedQueueRecording, NamesTheRecorderUntilItStops)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    EXPECT_EQ(queue->recorder(), nullptr);
    const auto recorder = new_recorder();
    ASSERT_EQ(queue->start_recording(recorder), Status::Ok);
    EXPECT_EQ(queue->recorder(), recorder);
    ASSERT_EQ(queue->stop_recording(*recorder), Status::Ok);
    EXPECT_EQ(queue->recorder(), nullptr);
    EXPECT_EQ(queue->last_recorder(), recorder);
}

TEST(Small_SharedQueueRecording, HasOneRecorderAtATime)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const auto recorder = new_recorder();
    ASSERT_EQ(queue->start_recording(recorder), Status::Ok);
    EXPECT_EQ(queue->start_recording(recorder), Status::Ok);
    EXPECT_EQ(queue->start_recording(new_recorder()), Status::GraphMisuse);
    EXPECT_EQ(queue->stop_recording(*new_recorder()), Status::GraphMisuse);
    EXPECT_EQ(queue->recorder(), recorder);
}

TEST(Small_SharedQueueRecording, ForgetsARecorderNobodyKeeps)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    {
        const auto recorder = new_recorder();
        ASSERT_EQ(queue->start_recording(recorder), Status::Ok);
        ASSERT_EQ(queue->stop_recording(*recorder), Status::Ok);
    }
    EXPECT_EQ(queue->last_recorder(), nullptr);
}

TEST(Small_SharedQueueRecording, RefusesAWaitForEverything)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const auto recorder = new_recorder();
    ASSERT_EQ(queue->start_recording(recorder), Status::Ok);
    EXPECT_EQ(queue->wait_for_all(), Status::GraphMisuse);
    ASSERT_EQ(queue->stop_recording(*recorder), Status::Ok);
    EXPECT_EQ(queue->wait_for_all(), Status::Ok);
}

TEST(Small_SharedQueueRecording, RefusesARecordedCommandWhereTheDeviceIsMeant)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    const EventTicket recorded = recorded_ticket(1, 0);
    EXPECT_EQ(queue->wait(recorded), Status::GraphMisuse);
    EXPECT_EQ(queue->has_ended(recorded).status(), Status::GraphMisuse);
    const EventReference earlier{&*queue, recorded};
    EventTicket ticket;
    EXPECT_EQ(queue->issue(K_SHARED_COPY, {&earlier, 1}, ticket), Status::GraphMisuse);
    EXPECT_TRUE(queue.recording().calls.empty());
}

TEST(Small_SharedQueueRecording, OpensNoStreamForAQueueThatOnlyRecords)
{
    RecordedSharedQueue queue(
        QueueSettings{QueueOrder::OutOfOrder, SushiSYCL::Runtime::MarkerTiming::Untimed, true});
    EXPECT_EQ(queue.recording().synchronisations, 0);
    queue.let_go();
    EXPECT_EQ(queue.recording().synchronisations, 0);
    EXPECT_EQ(queue.ends(), 1);
}

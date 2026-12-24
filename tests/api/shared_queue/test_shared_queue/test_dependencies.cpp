/**************************************************************************/
/* test_dependencies.cpp                                                  */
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
 * @file test_dependencies.cpp
 * @brief Tests which lane a command goes to and what it waits for.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

using Calls = std::vector<std::string>;

TEST(Small_SharedQueue, KeepsTheCommandsOfAnInOrderQueueInOneLane)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventTicket first = queue.copy_behind();
    const EventTicket second = queue.copy_behind();
    EXPECT_EQ(first.lane, second.lane);
    EXPECT_EQ(first.sequence + 1, second.sequence);
}

TEST(Small_SharedQueue, SpreadsCommandsWithoutAnOrderOverItsLanes)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    std::set<std::uint32_t> lanes;
    for (std::size_t command = 0; command < SharedQueue::K_LANES; ++command)
    {
        lanes.insert(queue.copy_behind().lane);
    }
    EXPECT_EQ(lanes.size(), SharedQueue::K_LANES);
}

TEST(Small_SharedQueue, PutsACommandInTheLaneOfTheOneItDependsOn)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    const EventTicket first = queue.copy_behind();
    const EventTicket second = queue.copy_behind(first);
    EXPECT_EQ(second.lane, first.lane);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "copy 4"}));
}

TEST(Small_SharedQueue, HoldsACommandBehindTheOtherLanesItDependsOn)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    const EventTicket first = queue.copy_behind();
    const EventTicket second = queue.copy_behind();
    const EventTicket both = queue.copy_behind(first, second);
    EXPECT_EQ(both.lane, second.lane);
    EXPECT_EQ(queue.recording().calls,
              (Calls{"copy 4", "copy 4", "record 1", "wait for 1", "copy 4"}));
}

TEST(Small_SharedQueue, HoldsACommandBehindTheOneOfAnotherQueue)
{
    RecordedSharedQueue upstream(QueueOrder::InOrder);
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventReference earlier{&*upstream, upstream.copy_behind()};
    EventTicket ticket;
    ASSERT_EQ(queue->issue(K_SHARED_COPY, {&earlier, 1}, ticket), Status::Ok);
    EXPECT_EQ(upstream.recording().calls, (Calls{"copy 4", "record 1"}));
    EXPECT_EQ(queue.recording().calls, (Calls{"wait for 1", "copy 4"}));
}

TEST(Small_SharedQueue, NumbersItsCommandsAcrossItsLanes)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    EXPECT_EQ(queue.copy_behind().submission, 1U);
    EXPECT_EQ(queue.copy_behind().submission, 2U);
}

TEST(Small_SharedQueue, SaysWhetherACommandHasEnded)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventTicket ticket = queue.copy_behind();
    EXPECT_FALSE(queue->has_ended(ticket).value());
    EXPECT_EQ(queue->drain_state(), DrainState::Running);
    queue.recording().is_reached = true;
    EXPECT_TRUE(queue->has_ended(ticket).value());
    EXPECT_EQ(queue->drain_state(), DrainState::Drained);
}

TEST(Small_SharedQueue, WaitsForEachLaneThatHasACommand)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    static_cast<void>(queue.copy_behind());
    static_cast<void>(queue.copy_behind());
    EXPECT_EQ(queue->wait_for_all(), Status::Ok);
    EXPECT_EQ(queue.recording().waits, 2);
}

TEST(Small_SharedQueue, KeepsTheTimeOfItsMarksOnlyWhenItIsAskedTo)
{
    const RecordedSharedQueue untimed(QueueOrder::OutOfOrder);
    const RecordedSharedQueue timed(
        QueueSettings{QueueOrder::OutOfOrder, SushiSYCL::Runtime::MarkerTiming::Timed});
    EXPECT_FALSE(untimed->is_timed());
    EXPECT_TRUE(timed->is_timed());
}

/**************************************************************************/
/* test_host_tasks.cpp                                                    */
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
 * @file test_host_tasks.cpp
 * @brief Tests host tasks among the commands of a shared queue.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <future>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <SushiSYCL/host_tasks/host_tasks.hpp>

#include "blocked_host_task.hpp"
#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::HostTasks;
using namespace SushiSYCL::Api;

using Calls = std::vector<std::string>;

namespace
{
    /// @brief Returns how many failures @p queue has shown since the last call.
    std::size_t count_failures(SharedQueue& queue)
    {
        std::array<Status, 8> room{};
        return queue.take_failures(room.data(), room.size());
    }
} // namespace

TEST(Medium_SharedQueueHostTasks, RunBetweenTheCommandsOfAnInOrderQueue)
{
    HostTasks tasks(2);
    RecordedSharedQueue queue(QueueOrder::InOrder);
    static_cast<void>(queue.copy_behind());
    BlockedHostTask task(queue, tasks);
    ASSERT_EQ(task.given(), Status::Ok);
    const EventTicket last = queue.copy_behind();
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "record 1"}));
    EXPECT_FALSE(queue->has_ended(task.ticket()).value());
    EXPECT_EQ(queue->drain_state(), DrainState::Held);
    task.end();
    ASSERT_EQ(queue->wait(last), Status::Ok);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "record 1", "copy 4", "record 2"}));
    EXPECT_TRUE(queue->has_ended(task.ticket()).value());
}

TEST(Medium_SharedQueueHostTasks, LeaveTheCommandsBeforeThemToWhoeverWaits)
{
    HostTasks tasks(1);
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventTicket before = queue.copy_behind();
    BlockedHostTask task(queue, tasks);
    static_cast<void>(queue.copy_behind());
    EXPECT_EQ(queue->wait(before), Status::Ok);
    EXPECT_FALSE(queue->has_ended(task.ticket()).value());
}

TEST(Medium_SharedQueueHostTasks, HoldNoCommandOfAnOutOfOrderQueueThatDidNotAsk)
{
    HostTasks tasks(1);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    const BlockedHostTask task(queue, tasks);
    EXPECT_EQ(task.ticket().lane, EventTicket::K_BESIDE_THE_LANES);
    static_cast<void>(queue.copy_behind());
    EXPECT_EQ(queue.recording().calls, Calls{"copy 4"});
}

TEST(Medium_SharedQueueHostTasks, HoldTheCommandsBehindThemInLanesOfTheirOwn)
{
    HostTasks tasks(1);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    const BlockedHostTask task(queue, tasks);
    std::set<std::uint32_t> lanes;
    EventTicket held;
    for (std::size_t command = 0; command <= SharedQueue::K_LANES; ++command)
    {
        held = queue.copy_behind(task.ticket());
        lanes.insert(held.lane);
    }
    EXPECT_EQ(lanes.size(), SharedQueue::K_LANES + 1);
    EXPECT_TRUE(queue.recording().calls.empty());
    EXPECT_EQ(queue.copy_behind(held).lane, held.lane);
    EXPECT_FALSE(lanes.contains(queue.copy_behind().lane));
    EXPECT_EQ(queue.recording().calls, Calls{"copy 4"});
}

TEST(Medium_SharedQueueHostTasks, UseTheirLanesAgain)
{
    HostTasks tasks(1);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    std::set<std::uint32_t> lanes;
    for (int round = 0; round < 3; ++round)
    {
        BlockedHostTask task(queue, tasks);
        for (std::size_t command = 0; command <= SharedQueue::K_LANES; ++command)
        {
            lanes.insert(queue.copy_behind(task.ticket()).lane);
        }
        task.end();
        ASSERT_EQ(queue->wait_for_all(), Status::Ok);
    }
    EXPECT_EQ(lanes.size(), SharedQueue::K_LANES + 1);
}

TEST(Medium_SharedQueueHostTasks, RunBehindTheEventsTheyAskFor)
{
    HostTasks tasks(2);
    RecordedSharedQueue other(QueueOrder::InOrder);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    BlockedHostTask first(other, tasks);
    const std::array<EventReference, 2> events{EventReference{&*other, first.ticket()},
                                               EventReference{&*queue, queue.copy_behind()}};
    BlockedHostTask second(queue, tasks, {events.data(), events.size()});
    second.end();
    EXPECT_FALSE(queue->has_ended(second.ticket()).value());
    first.end();
    EXPECT_EQ(queue->wait(second.ticket()), Status::Ok);
    EXPECT_EQ(queue.recording().waits, 1);
}

TEST(Medium_SharedQueueHostTasks, FailAnInOrderQueueUntilTheFailureIsTaken)
{
    HostTasks tasks(1);
    RecordedSharedQueue queue(QueueOrder::InOrder);
    BlockedHostTask task(queue, tasks);
    static_cast<void>(queue.copy_behind());
    task.end(Status::HostTaskFailed);
    ASSERT_EQ(queue->wait_for_all(), Status::Ok);
    EXPECT_EQ(queue.recording().calls, Calls{"record 1"});
    ASSERT_EQ(count_failures(*queue), 1U);
    static_cast<void>(queue.copy_behind());
    EXPECT_EQ(queue.recording().calls.back(), "copy 4");
    BlockedHostTask next(queue, tasks);
    next.end();
    ASSERT_EQ(queue->wait_for_all(), Status::Ok);
    EXPECT_EQ(count_failures(*queue), 0U);
}

TEST(Medium_SharedQueueHostTasks, FailOnlyTheCommandsBehindThemInAnOutOfOrderQueue)
{
    HostTasks tasks(1);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    BlockedHostTask task(queue, tasks);
    static_cast<void>(queue.copy_behind(task.ticket()));
    static_cast<void>(queue.copy_behind());
    task.end(Status::HostTaskFailed);
    ASSERT_EQ(queue->wait_for_all(), Status::Ok);
    std::size_t copies = 0;
    for (const std::string& call : queue.recording().calls)
    {
        copies += call == "copy 4" ? 1U : 0U;
    }
    EXPECT_EQ(copies, 1U);
    EXPECT_EQ(count_failures(*queue), 2U);
    EXPECT_EQ(count_failures(*queue), 0U);
}

TEST(Medium_SharedQueueHostTasks, MayNotWaitForTheirOwnQueue)
{
    for (const QueueOrder order : {QueueOrder::InOrder, QueueOrder::OutOfOrder})
    {
        HostTasks tasks(1);
        RecordedSharedQueue queue(order);
        std::promise<void> submitted;
        std::optional<Status> seen;
        EventTicket ticket;
        ASSERT_EQ(queue->run_on_host(
                      tasks,
                      [&queue, &seen, opened = submitted.get_future()]
                      {
                          opened.wait();
                          seen = queue->wait_for_all();
                          return Status::Ok;
                      },
                      {}, ticket),
                  Status::Ok);
        submitted.set_value();
        ASSERT_EQ(queue->wait(ticket), Status::Ok);
        EXPECT_EQ(seen, Status::SelfWait);
    }
}

TEST(Medium_SharedQueueHostTasks, EndBeforeTheirQueueDoes)
{
    HostTasks tasks(1);
    bool has_run = false;
    {
        RecordedSharedQueue queue(QueueOrder::OutOfOrder);
        EventTicket ticket;
        ASSERT_EQ(queue->run_on_host(
                      tasks,
                      [&has_run]
                      {
                          has_run = true;
                          return Status::Ok;
                      },
                      {}, ticket),
                  Status::Ok);
    }
    EXPECT_TRUE(has_run);
}

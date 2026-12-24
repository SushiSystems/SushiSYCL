/**************************************************************************/
/* test_barriers.cpp                                                      */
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
 * @file test_barriers.cpp
 * @brief Tests what a barrier of a shared queue holds back, and behind what.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

#include <SushiSYCL/host_tasks/host_tasks.hpp>
#include <SushiSYCL/shared_queue/empty_command.hpp>

#include "blocked_host_task.hpp"
#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::HostTasks;
using namespace SushiSYCL::Api;

using Calls = std::vector<std::string>;

namespace
{
    /// @brief Puts a barrier into @p queue behind @p dependencies and returns its name.
    EventTicket block(SharedQueue& queue, BarrierReach reach, const Dependencies& dependencies = {})
    {
        EventTicket ticket;
        const auto give_nothing = [](SushiSYCL::Runtime::InOrderQueue& lane,
                                     SushiSYCL::Runtime::QueueScratch& /*scratch*/)
        {
            return lane.issue(EmptyCommand{});
        };
        EXPECT_EQ(queue.block_through(give_nothing, reach, dependencies, ticket), Status::Ok);
        return ticket;
    }

    /// @brief Counts the calls of @p queue that begin with @p name.
    std::ptrdiff_t count_calls(RecordedSharedQueue& queue, const std::string& name)
    {
        return std::ranges::count_if(queue.recording().calls,
                                     [&name](const std::string& call)
                                     {
                                         return call.starts_with(name);
                                     });
    }
} // namespace

TEST(Small_SharedQueueBarriers, AreANumberInTheOneLaneOfAnInOrderQueue)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventTicket first = queue.copy_behind();
    const EventTicket barrier = block(*queue, BarrierReach::Everything);
    const EventTicket last = queue.copy_behind();
    EXPECT_EQ(barrier.sequence, first.sequence + 1);
    EXPECT_EQ(last.lane, barrier.lane);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "copy 4"}));
}

TEST(Small_SharedQueueBarriers, WaitForEveryLaneAndHoldEveryLaneOnce)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    for (std::size_t command = 0; command < SharedQueue::K_LANES; ++command)
    {
        static_cast<void>(queue.copy_behind());
    }
    static_cast<void>(block(*queue, BarrierReach::Everything));
    constexpr auto K_OTHER_LANES = static_cast<std::ptrdiff_t>(SharedQueue::K_LANES - 1);
    EXPECT_EQ(count_calls(queue, "wait for"), K_OTHER_LANES);
    std::set<std::uint32_t> lanes;
    for (std::size_t command = 0; command < 2 * SharedQueue::K_LANES; ++command)
    {
        lanes.insert(queue.copy_behind().lane);
    }
    EXPECT_EQ(lanes.size(), SharedQueue::K_LANES);
    EXPECT_EQ(count_calls(queue, "wait for"), 2 * K_OTHER_LANES);
}

TEST(Small_SharedQueueBarriers, WaitForNoOtherCommandThanTheirDependencies)
{
    RecordedSharedQueue upstream(QueueOrder::InOrder);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    static_cast<void>(queue.copy_behind());
    const EventReference earlier{&*upstream, upstream.copy_behind()};
    static_cast<void>(block(*queue, BarrierReach::Dependencies, {&earlier, 1}));
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "wait for 1"}));
    EXPECT_EQ(count_calls(upstream, "record"), 1);
}

TEST(Small_SharedQueueBarriers, HoldNoCommandBesideTheOthers)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    static_cast<void>(queue.copy_behind());
    static_cast<void>(block(*queue, BarrierReach::Everything));
    const std::ptrdiff_t waits = count_calls(queue, "wait for");
    for (std::size_t command = 0; command < SharedQueue::K_LANES; ++command)
    {
        EventTicket beside;
        ASSERT_EQ(queue->issue_beside(K_SHARED_COPY, {}, beside), Status::Ok);
    }
    EXPECT_EQ(count_calls(queue, "wait for"), waits);
}

TEST(Medium_SharedQueueBarriers, HoldLaterCommandsBehindAHostTaskWithoutNewLanes)
{
    HostTasks tasks(1);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    BlockedHostTask task(queue, tasks);
    static_cast<void>(block(*queue, BarrierReach::Everything));
    std::set<std::uint32_t> lanes;
    for (std::size_t command = 0; command < 3 * SharedQueue::K_LANES; ++command)
    {
        lanes.insert(queue.copy_behind().lane);
    }
    EXPECT_EQ(lanes.size(), SharedQueue::K_LANES);
    EXPECT_EQ(count_calls(queue, "copy"), 0);
    task.end();
    ASSERT_EQ(queue->wait_for_all(), Status::Ok);
    EXPECT_EQ(count_calls(queue, "copy"), 3 * static_cast<std::ptrdiff_t>(SharedQueue::K_LANES));
}

TEST(Medium_SharedQueueBarriers, HoldALaterHostTask)
{
    HostTasks tasks(2);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    BlockedHostTask first(queue, tasks);
    static_cast<void>(block(*queue, BarrierReach::Everything));
    BlockedHostTask second(queue, tasks);
    second.end();
    EXPECT_FALSE(queue->has_ended(second.ticket()).value());
    first.end();
    EXPECT_EQ(queue->wait(second.ticket()), Status::Ok);
}

TEST(Medium_SharedQueueBarriers, HoldNothingAnyMoreOnceTheirFailureIsTaken)
{
    HostTasks tasks(1);
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    BlockedHostTask task(queue, tasks);
    static_cast<void>(block(*queue, BarrierReach::Everything));
    static_cast<void>(queue.copy_behind());
    task.end(Status::HostTaskFailed);
    ASSERT_EQ(queue->wait_for_all(), Status::Ok);
    EXPECT_EQ(count_calls(queue, "copy"), 0);
    std::array<Status, 8> failures{};
    EXPECT_GE(queue->take_failures(failures.data(), failures.size()), 1U);
    for (std::size_t command = 0; command < SharedQueue::K_LANES; ++command)
    {
        static_cast<void>(queue.copy_behind());
    }
    ASSERT_EQ(queue->wait_for_all(), Status::Ok);
    EXPECT_EQ(count_calls(queue, "copy"), static_cast<std::ptrdiff_t>(SharedQueue::K_LANES));
}

/**************************************************************************/
/* test_beside.cpp                                                        */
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
 * @file test_beside.cpp
 * @brief Tests commands of a queue that keep out of its order, and marks as dependencies.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiSYCL/submission/host_point.hpp>

#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::HostPoint;
using namespace SushiSYCL::Api;

using Calls = std::vector<std::string>;

TEST(Small_SharedQueueBeside, KeepsACommandOutOfTheOrder)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventTicket first = queue.copy_behind();
    EventTicket beside;
    ASSERT_EQ(queue->issue_beside(K_SHARED_COPY, {}, beside), Status::Ok);
    const EventTicket last = queue.copy_behind();
    EXPECT_NE(beside.lane, first.lane);
    EXPECT_EQ(last.lane, first.lane);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "copy 4", "copy 4"}));
}

TEST(Small_SharedQueueBeside, HoldsSuchACommandBehindItsDependencies)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventReference first{&*queue, queue.copy_behind()};
    EventTicket beside;
    ASSERT_EQ(queue->issue_beside(K_SHARED_COPY, {&first, 1}, beside), Status::Ok);
    EXPECT_NE(beside.lane, first.ticket.lane);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "record 1", "wait for 1", "copy 4"}));
}

TEST(Small_SharedQueueBeside, HoldsACommandBehindAMark)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    HostPoint point = HostPoint::create({}).value();
    const MarkList marks{{point.mark()}};
    EventTicket ticket;
    ASSERT_EQ(queue->issue(K_SHARED_COPY, {nullptr, 0, &marks}, ticket), Status::Ok);
    EXPECT_EQ(queue.recording().calls, Calls{});
    point.reach(Status::Ok);
    EXPECT_EQ(queue.recording().calls, Calls{"copy 4"});
}

TEST(Small_SharedQueueBeside, MarksTheEndOfACommandUntilItIsKnownToHaveEnded)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventTicket ticket = queue.copy_behind();
    const auto end = queue->end_of(ticket).value();
    ASSERT_TRUE(end.has_value());
    EXPECT_TRUE(end->is_issued());
    queue.recording().is_reached = true;
    EXPECT_TRUE(end->is_reached().value());
    EXPECT_FALSE(queue->end_of(ticket).value().has_value());
}

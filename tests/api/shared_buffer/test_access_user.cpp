/**************************************************************************/
/* test_access_user.cpp                                                   */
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
 * @file test_access_user.cpp
 * @brief Tests what a map of regions asks those who use a buffer.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/access_user.hpp>

#include <gtest/gtest.h>

#include <type_traits>
#include <vector>

#include <SushiSYCL/submission/host_point.hpp>

#include "api/shared_queue/recorded_shared_queue.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::HostPoint;
using namespace SushiSYCL::Api;

TEST(Small_AccessUser, CopiesAndMovesWithoutThrowing)
{
    static_assert(std::is_nothrow_copy_constructible_v<AccessUser>);
    static_assert(std::is_nothrow_copy_assignable_v<AccessUser>);
    static_assert(std::is_nothrow_move_constructible_v<AccessUser>);
    static_assert(std::is_nothrow_move_assignable_v<AccessUser>);
}

TEST(Small_AccessUser, ReplacesTheEarlierCommandsOfItsLane)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const AccessUser first(*queue, queue.copy_behind());
    const AccessUser second(*queue, queue.copy_behind());
    EXPECT_TRUE(second.replaces(first));
    EXPECT_TRUE(second.replaces(second));
    EXPECT_FALSE(first.replaces(second));
}

TEST(Small_AccessUser, ReplacesNoCommandOfAnotherLaneOrQueue)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    RecordedSharedQueue other(QueueOrder::OutOfOrder);
    const AccessUser first(*queue, queue.copy_behind());
    const AccessUser second(*queue, queue.copy_behind());
    const AccessUser foreign(*other, other.copy_behind());
    EXPECT_FALSE(second.replaces(first));
    EXPECT_FALSE(foreign.replaces(first));
}

TEST(Small_AccessUser, EndsWithItsCommand)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const AccessUser user(*queue, queue.copy_behind());
    EXPECT_FALSE(user.has_ended());
    EXPECT_EQ(user.drain_state(), DrainState::Running);
    queue.recording().is_reached = true;
    EXPECT_TRUE(user.has_ended());
    EXPECT_EQ(user.queue(), &*queue);
}

TEST(Small_AccessUser, KeepsTheQueueOfItsCommand)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    queue.recording().is_reached = true;
    {
        const AccessUser user(*queue, queue.copy_behind());
        const AccessUser copy = user;
        queue.let_go();
        EXPECT_EQ(queue.ends(), 0);
        EXPECT_TRUE(copy.has_ended());
    }
    EXPECT_EQ(queue.ends(), 1);
}

TEST(Small_AccessUser, LastsAsLongAsTheAccessOfTheHost)
{
    HostPoint begun = HostPoint::create({}).value();
    HostPoint ended = HostPoint::create({}).value();
    const AccessUser user(begun.mark(), ended.mark());
    begun.reach(Status::Ok);
    EXPECT_EQ(user.wait_for_data(), Status::Ok);
    EXPECT_EQ(user.drain_state(), DrainState::Held);
    EXPECT_FALSE(user.has_ended());
    ended.reach(Status::Ok);
    EXPECT_EQ(user.drain_state(), DrainState::Drained);
    EXPECT_TRUE(user.has_ended());
    EXPECT_EQ(user.queue(), nullptr);
}

TEST(Small_AccessUser, ListsACommandByNameAndTheHostByAMark)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const HostPoint begun = HostPoint::create({}).value();
    const HostPoint ended = HostPoint::create({}).value();
    std::vector<EventReference> events;
    MarkList marks;
    AccessUser(*queue, queue.copy_behind()).list(events, marks);
    AccessUser(begun.mark(), ended.mark()).list(events, marks);
    ASSERT_EQ(events.size(), 1U);
    EXPECT_EQ(events[0].queue, &*queue);
    EXPECT_EQ(events[0].ticket.submission, 1U);
    EXPECT_EQ(marks.marks.size(), 1U);
}

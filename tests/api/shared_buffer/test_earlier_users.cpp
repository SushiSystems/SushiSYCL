/**************************************************************************/
/* test_earlier_users.cpp                                                 */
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
 * @file test_earlier_users.cpp
 * @brief Tests the list of those a command waits for.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/earlier_users.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/submission/host_point.hpp>

#include "api/shared_queue/recorded_shared_queue.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::HostPoint;
using namespace SushiSYCL::Api;

TEST(Small_EarlierUsers, KeepTheLastCommandOfALane)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const AccessUser first(*queue, queue.copy_behind());
    const AccessUser second(*queue, queue.copy_behind());
    EarlierUsers users;
    users.add(first);
    users.add(second);
    users.add(first);
    const Dependencies& list = users.list_with({});
    ASSERT_EQ(list.count, 1U);
    EXPECT_EQ(list.events[0].ticket.submission, 2U);
}

TEST(Small_EarlierUsers, AreListedBehindTheOnesTheProgramNamed)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    const EventReference named{&*queue, queue.copy_behind()};
    const HostPoint begun = HostPoint::create({}).value();
    const HostPoint ended = HostPoint::create({}).value();
    EarlierUsers users;
    users.add(AccessUser(*queue, queue.copy_behind()));
    users.add(AccessUser(begun.mark(), ended.mark()));
    const Dependencies& list = users.list_with({&named, 1});
    ASSERT_EQ(list.count, 2U);
    EXPECT_EQ(list.events[0].ticket.submission, 1U);
    EXPECT_EQ(list.events[1].ticket.submission, 2U);
    EXPECT_EQ(list.marks->marks.size(), 1U);
}

TEST(Small_EarlierUsers, WaitForEachLane)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    EarlierUsers users;
    users.add(AccessUser(*queue, queue.copy_behind()));
    users.add(AccessUser(*queue, queue.copy_behind()));
    EXPECT_EQ(users.wait_for_data(), Status::Ok);
    EXPECT_EQ(queue.recording().waits, 2);
}

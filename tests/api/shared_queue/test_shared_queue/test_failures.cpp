/**************************************************************************/
/* test_failures.cpp                                                      */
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
 * @file test_failures.cpp
 * @brief Tests who learns of the failure of a command.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>

#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Holds the room for the failures of a queue.
    using Room = std::array<Status, 4>;
} // namespace

TEST(Small_SharedQueueFailures, ReturnsTheFailureOfTheCommandItself)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    queue.recording().answers = {Status::OutOfHostMemory};
    EventTicket ticket;
    EXPECT_EQ(queue->issue(K_SHARED_COPY, {}, ticket), Status::OutOfHostMemory);
    Room room{};
    EXPECT_EQ(queue->take_failures(room.data(), room.size()), 0U);
    EXPECT_EQ(queue->issue(K_SHARED_COPY, {}, ticket), Status::Ok);
}

TEST(Small_SharedQueueFailures, KeepsAFailureFoundLaterUntilItIsTaken)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventTicket ticket = queue.copy_behind();
    queue.recording().marker = Status::BackendFailure;
    EXPECT_EQ(queue->wait(ticket), Status::Ok);
    queue.recording().marker = Status::Ok;
    Room room{};
    ASSERT_EQ(queue->take_failures(room.data(), room.size()), 1U);
    EXPECT_EQ(room[0], Status::BackendFailure);
    EXPECT_EQ(queue->take_failures(room.data(), room.size()), 0U);
}

TEST(Small_SharedQueueFailures, TakesOverAFailureOfTheQueueItWasPutBehind)
{
    RecordedSharedQueue upstream(QueueOrder::InOrder);
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const EventReference earlier{&*upstream, upstream.copy_behind()};
    EventTicket ticket;
    ASSERT_EQ(queue->issue(K_SHARED_COPY, {&earlier, 1}, ticket), Status::Ok);
    upstream.recording().marker = Status::BackendFailure;
    EXPECT_EQ(upstream->wait(earlier.ticket), Status::Ok);
    Room room{};
    ASSERT_EQ(queue->take_failures(room.data(), room.size()), 1U);
    EXPECT_EQ(room[0], Status::BackendFailure);
}

TEST(Small_SharedQueueFailures, GivesNoMoreFailuresThanThereIsRoomFor)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    queue.recording().marker = Status::BackendFailure;
    EXPECT_EQ(queue->wait(queue.copy_behind()), Status::Ok);
    EXPECT_EQ(queue->wait(queue.copy_behind()), Status::Ok);
    Status one = Status::Ok;
    EXPECT_EQ(queue->take_failures(&one, 1), 1U);
    EXPECT_EQ(queue->take_failures(&one, 1), 1U);
    EXPECT_EQ(queue->take_failures(&one, 1), 0U);
}

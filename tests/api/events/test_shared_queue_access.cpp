/**************************************************************************/
/* test_shared_queue_access.cpp                                           */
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
 * @file test_shared_queue_access.cpp
 * @brief Tests what the library answers a program about a queue.
 * @author Mustafa Garip
 * @see tests/api/events/README.md
 */

#include <SushiSYCL/events/shared_queue_access.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/devices/backend.hpp>

#include "counted_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Medium_SharedQueueAccess, TellsTheBackendAndTheCallbacksOfAQueue)
{
    int ends = 0;
    const QueueShare queue = queue_counting(ends);
    DeviceHandle device = nullptr;
    ASSERT_EQ(find_default_device(device), Status::Ok);
    EXPECT_EQ(backend_of_queue(*queue.get()), identify_device(device).backend);
    EXPECT_EQ(callbacks_of_queue(*queue.get()).data, &ends);
}

TEST(Medium_SharedQueueAccess, WaitsForACommandAndThenForAll)
{
    int ends = 0;
    const QueueShare queue = queue_counting(ends);
    const std::uint64_t source = 42;
    std::uint64_t destination = 0;
    EventTicket ticket;
    CommandTimes* times = nullptr;
    ASSERT_EQ(issue_copy(*queue.get(), &destination, &source, sizeof(source), {}, ticket, times),
              Status::Ok);
    EXPECT_EQ(wait_for_event(*queue.get(), ticket), Status::Ok);
    EXPECT_EQ(destination, 42U);
    bool has_ended = false;
    EXPECT_EQ(has_event_ended(*queue.get(), ticket, has_ended), Status::Ok);
    EXPECT_TRUE(has_ended);
    EXPECT_EQ(wait_for_queue(*queue.get()), Status::Ok);
    Status failure = Status::Ok;
    std::size_t count = 1;
    EXPECT_EQ(take_failures(*queue.get(), &failure, 1, count), Status::Ok);
    EXPECT_EQ(count, 0U);
}

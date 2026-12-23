/**************************************************************************/
/* test_command_times_access.cpp                                          */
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
 * @file test_command_times_access.cpp
 * @brief Tests the exported functions that read when a command ran.
 * @author Mustafa Garip
 * @see tests/api/events/README.md
 */

#include <SushiSYCL/events/command_times_access.hpp>

#include <gtest/gtest.h>

#include "counted_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Medium_CommandTimesAccess, ReadsTheTimesAfterTheQueueHasGone)
{
    int ends = 0;
    CommandTimes* times = nullptr;
    {
        const QueueShare queue = queue_counting(ends, true);
        EventTicket ticket;
        ASSERT_EQ(issue_nothing(*queue.get(), {}, ticket, times), Status::Ok);
        ASSERT_EQ(wait_for_event(*queue.get(), ticket), Status::Ok);
    }
    ASSERT_NE(times, nullptr);
    retain_times(*times);
    release_times(*times);
    CommandPeriod period;
    EXPECT_EQ(read_times(*times, period), Status::Ok);
    EXPECT_GT(period.submitted, 0U);
    EXPECT_LE(period.submitted, period.started);
    EXPECT_LE(period.started, period.ended);
    release_times(*times);
}

TEST(Medium_CommandTimesAccess, GivesNoTimesForAQueueThatNotesNone)
{
    int ends = 0;
    const QueueShare queue = queue_counting(ends);
    EventTicket ticket;
    CommandTimes* times = nullptr;
    ASSERT_EQ(issue_nothing(*queue.get(), {}, ticket, times), Status::Ok);
    EXPECT_EQ(times, nullptr);
    EXPECT_EQ(wait_for_event(*queue.get(), ticket), Status::Ok);
}

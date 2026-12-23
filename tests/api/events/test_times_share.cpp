/**************************************************************************/
/* test_times_share.cpp                                                   */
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
 * @file test_times_share.cpp
 * @brief Tests that the times of a command live as long as a share of them.
 * @author Mustafa Garip
 * @see tests/api/events/README.md
 */

#include <SushiSYCL/events/times_share.hpp>

#include <gtest/gtest.h>

#include "counted_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Medium_TimesShare, KeepsTheTimesWhenTheFirstShareIsGone)
{
    int ends = 0;
    const QueueShare queue = queue_counting(ends, true);
    EventTicket ticket;
    TimesShare first;
    ASSERT_EQ(issue_nothing(*queue.get(), {}, ticket, first.receive()), Status::Ok);
    ASSERT_EQ(wait_for_event(*queue.get(), ticket), Status::Ok);
    const TimesShare second = first;
    first = TimesShare();
    CommandPeriod period;
    EXPECT_EQ(read_times(*second.get(), period), Status::Ok);
    EXPECT_GT(period.ended, 0U);
}

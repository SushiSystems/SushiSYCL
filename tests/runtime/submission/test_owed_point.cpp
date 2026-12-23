/**************************************************************************/
/* test_owed_point.cpp                                                    */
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
 * @file test_owed_point.cpp
 * @brief Tests that a thread does not wait for a point it reaches itself.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#include <SushiSYCL/submission/owed_point.hpp>

#include <gtest/gtest.h>

#include "open_points.hpp"
#include "recorded_queue.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

TEST(Small_OwedPoint, RefusesTheWaitForThePointItself)
{
    const HostPoint point = open_point();
    const OwedPoint owed(point.mark());
    EXPECT_EQ(point.mark().wait(), Status::SelfWait);
}

TEST(Small_OwedPoint, RefusesTheWaitForAPointBehindIt)
{
    const HostPoint point = open_point();
    const HostPoint next = open_point({point.mark()});
    const HostPoint last = open_point({next.mark(), point.mark()});
    const OwedPoint owed(point.mark());
    EXPECT_EQ(last.mark().wait(), Status::SelfWait);
}

TEST(Small_OwedPoint, RefusesTheWaitForAQueueBehindIt)
{
    RecordingContext context;
    HostPoint point = open_point();
    const auto queue = queue_of(context);
    queue->after(point.mark());
    const Mark mark = queue->mark().value();
    {
        const OwedPoint owed(point.mark());
        EXPECT_EQ(mark.wait(), Status::SelfWait);
        EXPECT_EQ(queue->wait_until_idle(), Status::SelfWait);
        EXPECT_EQ(queue->finish(), Status::SelfWait);
    }
    point.reach(Status::Ok);
    EXPECT_EQ(queue->finish(), Status::Ok);
}

TEST(Small_OwedPoint, AllowsTheWaitForAMarkThatTheQueueHadBeforeIt)
{
    RecordingContext first;
    RecordingContext second;
    HostPoint earlier = open_point();
    HostPoint point = open_point();
    const auto queue = queue_of(first);
    queue->after(earlier.mark());
    const Mark before = queue->mark().value();
    queue->after(point.mark());
    const auto downstream = queue_of(second);
    downstream->after(before);
    const Mark behind = downstream->mark().value();
    earlier.reach(Status::Ok);
    const OwedPoint owed(point.mark());
    EXPECT_EQ(before.wait(), Status::Ok);
    EXPECT_EQ(behind.wait(), Status::Ok);
    EXPECT_EQ(queue->finish(), Status::SelfWait);
    point.reach(Status::Ok);
}

TEST(Small_OwedPoint, GoesBackToTheOneAroundIt)
{
    const HostPoint outer = open_point();
    HostPoint inner = open_point();
    const OwedPoint owed(outer.mark());
    {
        const OwedPoint nested(inner.mark());
        EXPECT_EQ(inner.mark().wait(), Status::SelfWait);
    }
    inner.reach(Status::Ok);
    EXPECT_EQ(inner.mark().wait(), Status::Ok);
    EXPECT_EQ(outer.mark().wait(), Status::SelfWait);
}

/**************************************************************************/
/* test_commands.cpp                                                      */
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
 * @file test_commands.cpp
 * @brief Tests what a queue gives its stream and what it does after a failure.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/in_order_queue.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiSYCL/submission/stream_commands.hpp>

#include "needed_set.hpp"
#include "recorded_queue.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

using Calls = std::vector<std::string>;

TEST(Small_InOrderQueue, GivesItsStreamEachCommandBeforeReturning)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    EXPECT_EQ(queue->issue(CopyCommand{nullptr, nullptr, 8}), Status::Ok);
    EXPECT_EQ(context.recording().calls, Calls{"copy 8"});
    EXPECT_EQ(queue->issue(SetCommand{nullptr, {}, 2}), Status::Ok);
    EXPECT_EQ(context.recording().calls, (Calls{"copy 8", "set 2"}));
    EXPECT_EQ(queue->issued(), 2U);
}

TEST(Small_InOrderQueue, SkipsCommandsAfterAFailureAndSaysWhy)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().answers = {Status::BackendFailure};
    EXPECT_EQ(queue->issue(K_SOME_COMMAND), Status::BackendFailure);
    EXPECT_EQ(queue->issue(K_SOME_COMMAND), Status::BackendFailure);
    EXPECT_EQ(queue->status(), Status::BackendFailure);
    EXPECT_EQ(context.recording().calls.size(), 1U);
}

TEST(Small_InOrderQueue, StillGivesACommandThatMustRunAfterAFailure)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().answers = {Status::BackendFailure};
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::BackendFailure);
    EXPECT_EQ(queue->issue(NeededSet{}), Status::Ok);
    EXPECT_EQ(context.recording().calls, (Calls{"copy 4", "set 1"}));
}

TEST(Small_InOrderQueue, HandsOverTheFirstFailureAndStartsAfresh)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().answers = {Status::OutOfHostMemory, Status::BackendFailure};
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::OutOfHostMemory);
    ASSERT_EQ(queue->issue(NeededSet{}), Status::BackendFailure);
    EXPECT_EQ(queue->finish(), Status::OutOfHostMemory);
    EXPECT_EQ(queue->finish(), Status::Ok);
    EXPECT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
}

TEST(Small_InOrderQueue, GivesTheFailureKnownByNowWithoutWaiting)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().answers = {Status::BackendFailure};
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::BackendFailure);
    EXPECT_EQ(queue->take_failure(), Status::BackendFailure);
    EXPECT_EQ(queue->take_failure(), Status::Ok);
    EXPECT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    EXPECT_EQ(context.recording().synchronisations, 0);
}

TEST(Small_InOrderQueue, HandsOverAFailureThatShowsAtTheEnd)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    const Mark mark = queue->mark().value();
    context.recording().end = Status::OutOfDeviceMemory;
    EXPECT_EQ(queue->finish(), Status::OutOfDeviceMemory);
    EXPECT_EQ(mark.wait(), Status::OutOfDeviceMemory);
    context.recording().end = Status::Ok;
    EXPECT_EQ(queue->finish(), Status::Ok);
}

TEST(Small_InOrderQueue, StaysFailedOnceItsDeviceIsBroken)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().answers = {Status::BackendFailure};
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::BackendFailure);
    context.recording().end = Status::KernelFault;
    EXPECT_EQ(queue->finish(), Status::KernelFault);
    context.recording().end = Status::Ok;
    EXPECT_EQ(queue->issue(K_SOME_COMMAND), Status::KernelFault);
    EXPECT_EQ(queue->finish(), Status::KernelFault);
}

TEST(Small_InOrderQueue, KnowsHowFarItCameOnceItHasDrained)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    ASSERT_EQ(queue->issue(K_SOME_COMMAND), Status::Ok);
    EXPECT_EQ(queue->completed(), 0U);
    EXPECT_EQ(queue->wait_until_idle(), Status::Ok);
    EXPECT_EQ(queue->completed(), 2U);
}

TEST(Small_InOrderQueue, GoesOnWhenTheBackendMakesNoMarker)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().marker_creation = Status::OutOfHostMemory;
    EXPECT_EQ(queue->mark().status(), Status::OutOfHostMemory);
    EXPECT_EQ(queue->status(), Status::Ok);
}

TEST(Small_InOrderQueue, GoesOnWhenTheStreamRecordsNoMarker)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    context.recording().answers = {Status::OutOfHostMemory};
    EXPECT_EQ(queue->mark().status(), Status::OutOfHostMemory);
    EXPECT_TRUE(queue->mark());
    EXPECT_EQ(context.recording().markers, 1);
}

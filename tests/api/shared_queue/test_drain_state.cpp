/**************************************************************************/
/* test_drain_state.cpp                                                   */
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
 * @file test_drain_state.cpp
 * @brief Tests what a mark says about the commands before it.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/drain_state.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/submission/host_point.hpp>

#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Small_DrainState, IsRunningUntilTheDeviceReachesTheMark)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const auto end = queue->end_of(queue.copy_behind()).value();
    EXPECT_EQ(drain_state_of(*end), DrainState::Running);

    queue.recording().is_reached = true;
    EXPECT_EQ(drain_state_of(*end), DrainState::Drained);
}

TEST(Small_DrainState, IsDrainedAtAMarkOfAFailure)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    const auto end = queue->end_of(queue.copy_behind()).value();
    queue.recording().is_reached = true;
    queue.recording().end = Status::BackendFailure;
    EXPECT_EQ(drain_state_of(*end), DrainState::Drained);
}

TEST(Small_DrainState, IsHeldWhileTheHostOwesThePoint)
{
    auto point = SushiSYCL::Runtime::HostPoint::create({}).value();
    EXPECT_EQ(drain_state_of(point.mark()), DrainState::Held);

    point.reach(Status::Ok);
    EXPECT_EQ(drain_state_of(point.mark()), DrainState::Drained);
}

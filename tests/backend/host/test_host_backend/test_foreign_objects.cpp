/**************************************************************************/
/* test_foreign_objects.cpp                                               */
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
 * @file test_foreign_objects.cpp
 * @brief Tests that the host refuses the streams and markers of another backend.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>

#include <SushiSYCL/group_progress/cooperative_launch.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>

#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

TEST(Medium_HostForeignObjects, AreRefusedAsMarkers)
{
    SushiSYCL::RecordingBackend::RecordingContext other;
    const std::unique_ptr<Marker> foreign = other.create_marker(MarkerTiming::Timed).value();
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const std::unique_ptr<Marker> marker = context->create_marker(MarkerTiming::Timed).value();
    EXPECT_EQ(stream->wait_for(*foreign), Status::ForeignObject);
    EXPECT_EQ(stream->record(*foreign), Status::ForeignObject);
    EXPECT_EQ(marker->elapsed_since(*foreign).status(), Status::ForeignObject);
    EXPECT_EQ(stream->synchronise(), Status::Ok);
}

TEST(Medium_HostForeignObjects, AreRefusedAsStreams)
{
    SushiSYCL::RecordingBackend::RecordingContext other;
    const std::unique_ptr<Stream> foreign = other.create_stream().value();
    const std::unique_ptr<Context> context = open_host(1);
    const auto nothing = [](const SushiSYCL::WorkItemPlace&)
    {
    };
    auto* const cooperation = context->capability<CooperativeLaunchCapability>();
    EXPECT_EQ(cooperation->launch(*foreign, launch_of(nothing, {1, 1, 1}, {1, 1, 1})),
              Status::ForeignObject);
    EXPECT_TRUE(other.recording().calls.empty());
}

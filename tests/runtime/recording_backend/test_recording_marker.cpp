/**************************************************************************/
/* test_recording_marker.cpp                                              */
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
 * @file test_recording_marker.cpp
 * @brief Tests that a marker answers from its recording.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_marker.hpp>

#include <gtest/gtest.h>

#include <chrono>

using namespace SushiSYCL::RecordingBackend;
using SushiSYCL::Status;

TEST(Small_RecordingMarker, IsReachedWhenTheRecordingSaysSo)
{
    Recording recording;
    const RecordingMarker marker(recording, 1);
    EXPECT_FALSE(marker.is_reached().value());
    recording.is_reached = true;
    EXPECT_TRUE(marker.is_reached().value());
    EXPECT_EQ(recording.questions, 2);
}

TEST(Small_RecordingMarker, FailsAsTheRecordingSays)
{
    Recording recording;
    recording.marker = Status::KernelFault;
    const RecordingMarker marker(recording, 1);
    EXPECT_EQ(marker.is_reached().status(), Status::KernelFault);
    EXPECT_EQ(marker.wait(), Status::KernelFault);
    EXPECT_EQ(recording.waits, 1);
}

TEST(Small_RecordingMarker, TakesItsNumberForItsTime)
{
    Recording recording;
    const RecordingMarker first(recording, 2);
    const RecordingMarker second(recording, 5);
    EXPECT_EQ(second.elapsed_since(first).value(), std::chrono::nanoseconds(3));
}

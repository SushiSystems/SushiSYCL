/**************************************************************************/
/* test_recording_stream.cpp                                              */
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
 * @file test_recording_stream.cpp
 * @brief Tests that a stream writes its commands down and answers as told.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_stream.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <string>
#include <vector>

#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/recording_backend/recording_marker.hpp>

using namespace SushiSYCL::RecordingBackend;
using SushiSYCL::Status;

namespace
{
    /// @brief Is a marker the recording backend did not make.
    class ForeignMarker final
        : public SushiSYCL::Runtime::OwnObject<ForeignMarker, SushiSYCL::Runtime::Marker>
    {
        public:
            [[nodiscard]] SushiSYCL::Result<bool> is_reached() const override
            {
                return true;
            }

            Status wait() const override
            {
                return Status::Ok;
            }

            [[nodiscard]] SushiSYCL::Result<std::chrono::nanoseconds>
            elapsed_since(const SushiSYCL::Runtime::Marker& /*earlier*/) const override
            {
                return Status::Unsupported;
            }

            [[nodiscard]] SushiSYCL::Result<std::chrono::steady_clock::time_point>
            reached_at() const override
            {
                return Status::Unsupported;
            }
    };
} // namespace

TEST(Small_RecordingStream, WritesEachCommandDownInItsOrder)
{
    Recording recording;
    RecordingStream stream(recording);
    RecordingMarker marker(recording, 3, SushiSYCL::Runtime::MarkerTiming::Untimed);
    EXPECT_EQ(stream.copy(nullptr, nullptr, 16), Status::Ok);
    EXPECT_EQ(stream.record(marker), Status::Ok);
    EXPECT_EQ(stream.wait_for(marker), Status::Ok);
    EXPECT_EQ(recording.calls, (std::vector<std::string>{"copy 16", "record 3", "wait for 3"}));
}

TEST(Small_RecordingStream, GivesTheAnswersInTheirOrderAndThenAgrees)
{
    Recording recording;
    recording.answers = {Status::BackendFailure, Status::OutOfHostMemory};
    RecordingStream stream(recording);
    EXPECT_EQ(stream.copy(nullptr, nullptr, 1), Status::BackendFailure);
    EXPECT_EQ(stream.copy(nullptr, nullptr, 1), Status::OutOfHostMemory);
    EXPECT_EQ(stream.copy(nullptr, nullptr, 1), Status::Ok);
}

TEST(Small_RecordingStream, EndsAsTheRecordingSays)
{
    Recording recording;
    recording.end = Status::KernelFault;
    RecordingStream stream(recording);
    EXPECT_EQ(stream.synchronise(), Status::KernelFault);
    EXPECT_EQ(recording.synchronisations, 1);
}

TEST(Small_RecordingStream, RefusesAMarkerItsBackendDidNotMake)
{
    Recording recording;
    RecordingStream stream(recording);
    ForeignMarker marker;
    EXPECT_EQ(stream.wait_for(marker), Status::ForeignObject);
    EXPECT_EQ(stream.record(marker), Status::ForeignObject);
    EXPECT_TRUE(recording.calls.empty());
}

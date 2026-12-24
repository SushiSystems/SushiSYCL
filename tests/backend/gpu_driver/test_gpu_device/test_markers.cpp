/**************************************************************************/
/* test_markers.cpp                                                       */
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
 * @file test_markers.cpp
 * @brief Tests the markers of a GPU over a driver that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_device.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    using Calls = std::vector<std::string>;
} // namespace

TEST(Small_GpuMarker, RecordsAndWaitsThroughItsEvent)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const std::unique_ptr<Marker> marker = context->create_marker(MarkerTiming::Untimed).value();
    record.calls.clear();
    EXPECT_EQ(stream->record(*marker), Status::Ok);
    EXPECT_EQ(stream->wait_for(*marker), Status::Ok);
    EXPECT_EQ(marker->wait(), Status::Ok);
    EXPECT_EQ(record.calls, (Calls{"record", "wait_for", "wait"}));
}

TEST(Small_GpuMarker, SaysWhatTheDriverSaysAboutItsEvent)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::unique_ptr<Marker> marker = context->create_marker(MarkerTiming::Untimed).value();
    EXPECT_TRUE(marker->is_reached().value());
    record.is_event_reached = false;
    EXPECT_FALSE(marker->is_reached().value());
}

TEST(Small_GpuMarker, KeepsNoTimeUnlessItIsTimed)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const std::unique_ptr<Marker> plain = context->create_marker(MarkerTiming::Untimed).value();
    const std::unique_ptr<Marker> timed = context->create_marker(MarkerTiming::Timed).value();
    ASSERT_EQ(stream->record(*plain), Status::Ok);
    ASSERT_EQ(stream->record(*timed), Status::Ok);
    EXPECT_EQ(plain->reached_at().status(), Status::Unsupported);
    EXPECT_EQ(timed->elapsed_since(*plain).status(), Status::Unsupported);
    EXPECT_EQ(plain->elapsed_since(*timed).status(), Status::Unsupported);
}

TEST(Small_GpuMarker, TellsTheDriversMillisecondsInNanoseconds)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::unique_ptr<Marker> start = context->create_marker(MarkerTiming::Timed).value();
    const std::unique_ptr<Marker> end = context->create_marker(MarkerTiming::Timed).value();
    record.milliseconds = 1.5F;
    EXPECT_EQ(end->elapsed_since(*start).value(), std::chrono::microseconds(1500));
}

TEST(Small_GpuMarker, PutsItsEventOnTheClockOfTheHost)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const std::unique_ptr<Marker> marker = context->create_marker(MarkerTiming::Timed).value();
    const auto before = std::chrono::steady_clock::now();
    ASSERT_EQ(stream->record(*marker), Status::Ok);
    const auto after = std::chrono::steady_clock::now();
    // The driver says the event came 8 ms after the reference taken while it was recorded.
    record.milliseconds = 8.0F;
    const auto reached = marker->reached_at().value();
    EXPECT_GE(reached, before + std::chrono::milliseconds(8));
    EXPECT_LE(reached, after + std::chrono::milliseconds(8));
}

TEST(Small_GpuMarker, SharesOneReferenceBetweenMarkersRecordedTogether)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const std::unique_ptr<Marker> first = context->create_marker(MarkerTiming::Timed).value();
    const std::unique_ptr<Marker> second = context->create_marker(MarkerTiming::Timed).value();
    ASSERT_EQ(stream->record(*first), Status::Ok);
    record.calls.clear();
    ASSERT_EQ(stream->record(*second), Status::Ok);
    EXPECT_EQ(record.calls, (Calls{"record"}));
}

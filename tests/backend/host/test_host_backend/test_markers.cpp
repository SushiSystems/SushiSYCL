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
 * @brief Tests the markers of host streams: when they are reached and what they time.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>

#include "gate_kernel.hpp"
#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Is a kernel that copies one number.
    struct Read
    {
            const int* from;
            int* to;

            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
                *to = *from;
            }
    };
} // namespace

TEST(Medium_HostMarkers, CountAsReachedBeforeAnyoneRecordsThem)
{
    const std::unique_ptr<Context> context = open_host(1);
    const auto marker = context->create_marker(MarkerTiming::Untimed).value();
    EXPECT_TRUE(marker->is_reached().value());
    EXPECT_EQ(marker->wait(), Status::Ok);
}

TEST(Medium_HostMarkers, AreReachedOnceTheCommandsBeforeThemHaveEnded)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const auto marker = context->create_marker(MarkerTiming::Untimed).value();
    std::atomic<bool> is_open{false};
    ASSERT_EQ(stream->launch(launch_of(Gate{&is_open}, K_ONE_ITEM)), Status::Ok);
    ASSERT_EQ(stream->record(*marker), Status::Ok);
    EXPECT_FALSE(marker->is_reached().value());
    open(is_open);
    EXPECT_EQ(marker->wait(), Status::Ok);
    EXPECT_TRUE(marker->is_reached().value());
}

TEST(Medium_HostMarkers, HoldAnotherStreamOnTheOnlyWorkerWithoutBlockingIt)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> writer = context->create_stream().value();
    const std::unique_ptr<Stream> reader = context->create_stream().value();
    const auto written = context->create_marker(MarkerTiming::Untimed).value();
    std::atomic<bool> is_open{false};
    const int source = 3;
    int middle = 0;
    int result = 0;
    ASSERT_EQ(writer->launch(launch_of(Gate{&is_open}, K_ONE_ITEM)), Status::Ok);
    ASSERT_EQ(writer->launch(launch_of(Read{&source, &middle}, K_ONE_ITEM)), Status::Ok);
    ASSERT_EQ(writer->record(*written), Status::Ok);
    ASSERT_EQ(reader->wait_for(*written), Status::Ok);
    ASSERT_EQ(reader->launch(launch_of(Read{&middle, &result}, K_ONE_ITEM)), Status::Ok);
    open(is_open);
    ASSERT_EQ(reader->synchronise(), Status::Ok);
    EXPECT_EQ(result, 3);
}

TEST(Medium_HostMarkers, MayBeRecordedAgain)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const auto marker = context->create_marker(MarkerTiming::Untimed).value();
    ASSERT_EQ(stream->record(*marker), Status::Ok);
    ASSERT_EQ(marker->wait(), Status::Ok);
    std::atomic<bool> is_open{false};
    ASSERT_EQ(stream->launch(launch_of(Gate{&is_open}, K_ONE_ITEM)), Status::Ok);
    ASSERT_EQ(stream->record(*marker), Status::Ok);
    EXPECT_FALSE(marker->is_reached().value());
    open(is_open);
    EXPECT_EQ(marker->wait(), Status::Ok);
}

TEST(Medium_HostMarkers, TimeTheCommandsBetweenTwoOfThem)
{
    using namespace std::chrono_literals;
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const auto start = context->create_marker(MarkerTiming::Timed).value();
    const auto end = context->create_marker(MarkerTiming::Timed).value();
    const auto spin = [](std::uint64_t, std::uint64_t, std::uint64_t)
    {
        const auto until = std::chrono::steady_clock::now() + 2ms;
        while (std::chrono::steady_clock::now() < until)
        {
        }
    };
    ASSERT_EQ(stream->record(*start), Status::Ok);
    ASSERT_EQ(stream->launch(launch_of(spin, K_ONE_ITEM)), Status::Ok);
    ASSERT_EQ(stream->record(*end), Status::Ok);
    ASSERT_EQ(end->wait(), Status::Ok);
    EXPECT_GE(end->elapsed_since(*start).value(), 2ms);
}

TEST(Medium_HostMarkers, GiveNoTimeWhenOneOfThemIsUntimed)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const auto start = context->create_marker(MarkerTiming::Untimed).value();
    const auto end = context->create_marker(MarkerTiming::Timed).value();
    ASSERT_EQ(stream->record(*start), Status::Ok);
    ASSERT_EQ(stream->record(*end), Status::Ok);
    ASSERT_EQ(end->wait(), Status::Ok);
    EXPECT_EQ(end->elapsed_since(*start).status(), Status::Unsupported);
}

TEST(Medium_HostMarkers, GiveTheTimeOnTheClockOfTheHost)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const auto timed = context->create_marker(MarkerTiming::Timed).value();
    const auto untimed = context->create_marker(MarkerTiming::Untimed).value();
    const auto before = std::chrono::steady_clock::now();
    ASSERT_EQ(stream->record(*timed), Status::Ok);
    ASSERT_EQ(stream->record(*untimed), Status::Ok);
    ASSERT_EQ(untimed->wait(), Status::Ok);
    EXPECT_GE(timed->reached_at().value(), before);
    EXPECT_LE(timed->reached_at().value(), std::chrono::steady_clock::now());
    EXPECT_EQ(untimed->reached_at().status(), Status::Unsupported);
}

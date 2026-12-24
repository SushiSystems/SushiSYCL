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
 * @brief Tests how markers use the one-shot events of Level Zero.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_backend.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <memory>

#include "fake_level_zero.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Opens the fake GPU with two streams and one marker for each test.
    class Small_LevelZeroMarker : public testing::Test
    {
        protected:
            std::unique_ptr<Context> context_ = open_fake_level_zero();
            std::unique_ptr<Stream> first_ = context_->create_stream().value();
            std::unique_ptr<Stream> second_ = context_->create_stream().value();
            std::unique_ptr<Marker> marker_ =
                context_->create_marker(MarkerTiming::Untimed).value();
    };
} // namespace

TEST_F(Small_LevelZeroMarker, CountsAsReachedBeforeItIsRecorded)
{
    EXPECT_TRUE(marker_->is_reached().value());
    EXPECT_EQ(marker_->wait(), Status::Ok);
    EXPECT_EQ(first_->wait_for(*marker_), Status::Ok);
    EXPECT_EQ(level_zero_calls_of("list_wait_on_events"), 0U);
}

TEST_F(Small_LevelZeroMarker, HoldsAStreamUntilItIsReached)
{
    level_zero_record().is_slow = true;
    ASSERT_EQ(first_->record(*marker_), Status::Ok);
    EXPECT_FALSE(marker_->is_reached().value());
    EXPECT_EQ(second_->wait_for(*marker_), Status::Ok);
    EXPECT_EQ(level_zero_calls_of("list_wait_on_events"), 1U);
    level_zero_record().finish();
    EXPECT_TRUE(marker_->is_reached().value());
}

TEST_F(Small_LevelZeroMarker, UsesFewEventsForManyRecords)
{
    for (int turn = 0; turn < 1000; ++turn)
    {
        ASSERT_EQ(first_->record(*marker_), Status::Ok);
    }
    EXPECT_LE(level_zero_calls_of("event_create"), 2U);
}

TEST_F(Small_LevelZeroMarker, ResetsNoEventAStreamMayStillWaitFor)
{
    LevelZeroRecord& record = level_zero_record();
    record.is_slow = true;
    ASSERT_EQ(first_->record(*marker_), Status::Ok);
    ASSERT_EQ(second_->wait_for(*marker_), Status::Ok);
    record.finish();
    // The event is reached, and the second stream has not told that it has passed the wait.
    for (int turn = 0; turn < 10; ++turn)
    {
        ASSERT_EQ(first_->record(*marker_), Status::Ok);
        record.finish();
    }
    EXPECT_EQ(record.waited.at(0)->resets, 0);

    // A marker the second stream reaches says so.
    const std::unique_ptr<Marker> later = context_->create_marker(MarkerTiming::Untimed).value();
    ASSERT_EQ(second_->record(*later), Status::Ok);
    record.finish();
    for (int turn = 0; turn < 10; ++turn)
    {
        ASSERT_EQ(second_->record(*later), Status::Ok);
        ASSERT_EQ(first_->record(*marker_), Status::Ok);
        record.finish();
    }
    EXPECT_GT(record.waited.at(0)->resets, 0);
}

TEST_F(Small_LevelZeroMarker, UsesFewEventsWhenTwoStreamsTakeTurns)
{
    LevelZeroRecord& record = level_zero_record();
    record.is_slow = true;
    const std::unique_ptr<Marker> answer = context_->create_marker(MarkerTiming::Untimed).value();
    for (int turn = 0; turn < 1000; ++turn)
    {
        ASSERT_EQ(first_->record(*marker_), Status::Ok);
        ASSERT_EQ(second_->wait_for(*marker_), Status::Ok);
        ASSERT_EQ(second_->record(*answer), Status::Ok);
        ASSERT_EQ(first_->wait_for(*answer), Status::Ok);
        record.finish();
    }
    EXPECT_LT(record.events.size(), 20U);
}

TEST_F(Small_LevelZeroMarker, LetsGoOfTheEventsOfAStreamThatRecordsNothing)
{
    LevelZeroRecord& record = level_zero_record();
    record.is_slow = true;
    for (int turn = 0; turn < 1000; ++turn)
    {
        ASSERT_EQ(first_->record(*marker_), Status::Ok);
        ASSERT_EQ(second_->wait_for(*marker_), Status::Ok);
        record.finish();
    }
    EXPECT_LT(record.events.size(), 300U);
}

TEST_F(Small_LevelZeroMarker, MeasuresTimeAcrossTheEndOfTheTimer)
{
    const std::unique_ptr<Marker> start = context_->create_marker(MarkerTiming::Timed).value();
    const std::unique_ptr<Marker> end = context_->create_marker(MarkerTiming::Timed).value();
    // The timer of the fake GPU has 32 bits and counts microseconds.
    level_zero_record().ticks = 0xffffffff;
    ASSERT_EQ(first_->record(*start), Status::Ok);
    level_zero_record().ticks = 1499;
    ASSERT_EQ(first_->record(*end), Status::Ok);
    EXPECT_EQ(end->elapsed_since(*start).value(), std::chrono::microseconds(1500));
}

TEST_F(Small_LevelZeroMarker, DestroysEveryEventWithTheContext)
{
    ASSERT_EQ(first_->record(*marker_), Status::Ok);
    marker_.reset();
    first_.reset();
    second_.reset();
    context_.reset();
    EXPECT_EQ(level_zero_calls_of("event_destroy"), level_zero_calls_of("event_create"));
    EXPECT_EQ(level_zero_calls_of("event_pool_destroy"), level_zero_calls_of("event_pool_create"));
    EXPECT_EQ(level_zero_calls_of("context_destroy"), 1U);
}

/**************************************************************************/
/* test_tickets.cpp                                                       */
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
 * @file test_tickets.cpp
 * @brief Tests that a wait HIP ends well is believed only with the ticket behind its commands.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_driver.hpp>

#include <gtest/gtest.h>

#include <algorithm>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/backend_interface/marker.hpp>

#include "fake_hip.hpp"

using namespace SushiSYCL::HipBackend;
using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;
using SushiSYCL::Runtime::MarkerTiming;

namespace
{
    /// @brief Opens a device of the fake runtime whose waits are checked by tickets.
    class Small_HipTickets : public testing::Test
    {
        protected:
            GpuDriver driver_ = open_checked_hip_driver(fake_hip(), 0, WaitCheck::Ticket).value();
            EventHandle event_ = driver_.events->create_event(MarkerTiming::Untimed).value();
            StreamHandle stream_{};

            void TearDown() override
            {
                driver_.events->destroy_event(event_);
            }
    };
} // namespace

TEST_F(Small_HipTickets, AWaitForAnEventEndsWellWithTheTicket)
{
    ASSERT_EQ(driver_.streams->record(stream_, event_), Status::Ok);
    EXPECT_EQ(driver_.events->wait(event_), Status::Ok);
    EXPECT_TRUE(driver_.events->is_reached(event_).value());
}

TEST_F(Small_HipTickets, AWaitForAnEventWithoutItsTicketTellsThatTheDeviceIsLost)
{
    const SushiLog::LogCapture capture;
    hip_record().runs_commands = false;
    ASSERT_EQ(driver_.streams->record(stream_, event_), Status::Ok);
    EXPECT_EQ(driver_.events->wait(event_), Status::DeviceLost);
}

TEST_F(Small_HipTickets, AnEventReachedWithoutItsTicketTellsThatTheDeviceIsLost)
{
    const SushiLog::LogCapture capture;
    hip_record().runs_commands = false;
    ASSERT_EQ(driver_.streams->record(stream_, event_), Status::Ok);
    EXPECT_EQ(driver_.events->is_reached(event_).status(), Status::DeviceLost);
}

TEST_F(Small_HipTickets, AnEventHipHasNotReachedIsNotLost)
{
    constexpr int K_HIP_NOT_READY = 600;
    hip_record().runs_commands = false;
    hip_record().failures["event_query"] = K_HIP_NOT_READY;
    ASSERT_EQ(driver_.streams->record(stream_, event_), Status::Ok);
    EXPECT_FALSE(driver_.events->is_reached(event_).value());
}

TEST_F(Small_HipTickets, AnEventNobodyRecordedCountsAsReached)
{
    EXPECT_TRUE(driver_.events->is_reached(event_).value());
}

TEST_F(Small_HipTickets, SynchroniseEndsWellWithTheTicket)
{
    EXPECT_EQ(driver_.streams->synchronise(stream_), Status::Ok);
}

TEST_F(Small_HipTickets, SynchroniseWithoutTheTicketTellsThatTheDeviceIsLost)
{
    const SushiLog::LogCapture capture;
    hip_record().runs_commands = false;
    EXPECT_EQ(driver_.streams->synchronise(stream_), Status::DeviceLost);
}

TEST_F(Small_HipTickets, SynchroniseWaitsForTheStreamWhenNoTicketIsWritten)
{
    const SushiLog::LogCapture capture;
    hip_record().failures["stream_write_value_32"] = 1;
    EXPECT_NE(driver_.streams->synchronise(stream_), Status::Ok);
    EXPECT_EQ(hip_record().calls_of("stream_synchronize"), 1U);
}

TEST_F(Small_HipTickets, WritesTheTicketBeforeTheEvent)
{
    ASSERT_EQ(driver_.streams->record(stream_, event_), Status::Ok);
    const auto& calls = hip_record().calls;
    EXPECT_LT(std::ranges::find(calls, "stream_write_value_32"),
              std::ranges::find(calls, "event_record"));
}

TEST_F(Small_HipTickets, HandsHipItsOwnEvent)
{
    ASSERT_EQ(driver_.streams->record(stream_, event_), Status::Ok);
    EXPECT_EQ(hip_record().event, &fake_handle);
    hip_record().event = nullptr;
    ASSERT_EQ(driver_.streams->wait_for(stream_, event_), Status::Ok);
    EXPECT_EQ(hip_record().event, &fake_handle);
}

TEST_F(Small_HipTickets, AWordWithATicketOnItsWayIsNotUsedAgain)
{
    hip_record().runs_commands = false;
    const EventHandle earlier = driver_.events->create_event(MarkerTiming::Untimed).value();
    ASSERT_EQ(driver_.streams->record(stream_, earlier), Status::Ok);
    const void* const awaited = hip_record().written_word;
    driver_.events->destroy_event(earlier);

    hip_record().runs_commands = true;
    ASSERT_EQ(driver_.streams->synchronise(stream_), Status::Ok);
    EXPECT_NE(hip_record().written_word, awaited);
}

TEST_F(Small_HipTickets, AWordWhoseTicketIsThereIsUsedAgain)
{
    ASSERT_EQ(driver_.streams->synchronise(stream_), Status::Ok);
    const void* const first = hip_record().written_word;
    ASSERT_EQ(driver_.streams->synchronise(stream_), Status::Ok);
    EXPECT_EQ(hip_record().written_word, first);
}

TEST(Small_HipDriverWithoutTickets, WritesNone)
{
    const GpuDriver driver = open_checked_hip_driver(fake_hip(), 0, WaitCheck::Driver).value();
    ASSERT_EQ(driver.streams->synchronise(StreamHandle{}), Status::Ok);
    EXPECT_EQ(hip_record().calls_of("stream_write_value_32"), 0U);
}

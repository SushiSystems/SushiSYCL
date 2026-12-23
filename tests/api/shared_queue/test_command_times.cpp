/**************************************************************************/
/* test_command_times.cpp                                                 */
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
 * @file test_command_times.cpp
 * @brief Tests what the notes of a command say about when it ran.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/command_times.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <utility>

#include <SushiSYCL/event_tickets/share.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>

using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::RecordingContext;
using SushiSYCL::Runtime::InOrderQueue;
using namespace SushiSYCL::Api;
using namespace std::chrono_literals;

namespace
{
    /// @brief Calls the object itself, as the library does.
    struct OwnCounting
    {
            static void retain(CommandTimes& times) noexcept
            {
                times.retain();
            }

            static void release(CommandTimes& times) noexcept
            {
                times.release();
            }
    };

    using Times = Share<CommandTimes, OwnCounting>;
} // namespace

TEST(Small_CommandTimes, ReadTheMarksAroundACommand)
{
    RecordingContext context;
    const auto queue =
        InOrderQueue::create(context, 1, SushiSYCL::Runtime::MarkerTiming::Timed).value();
    const Times times(new CommandTimes());
    const auto earlier = queue->mark();
    auto start = queue->mark();
    times.get()->note_marks(std::move(start), queue->mark());
    const CommandPeriod period = times.get()->read().value();
    EXPECT_EQ(period.started, 2U);
    EXPECT_EQ(period.ended, 3U);
}

TEST(Small_CommandTimes, ReadThePeriodOfWorkOfTheHost)
{
    const Times times(new CommandTimes());
    times.get()->note_host_work(CommandTimes::Time(4us), CommandTimes::Time(6us));
    const CommandPeriod period = times.get()->read().value();
    EXPECT_EQ(period.started, 4000U);
    EXPECT_EQ(period.ended, 6000U);
}

TEST(Small_CommandTimes, KeepWhenTheCommandWasGiven)
{
    const auto before = std::chrono::steady_clock::now().time_since_epoch();
    const Times times(new CommandTimes());
    const auto after = std::chrono::steady_clock::now().time_since_epoch();
    times.get()->note_host_work({}, {});
    const std::chrono::nanoseconds submitted(times.get()->read().value().submitted);
    EXPECT_GE(submitted, before);
    EXPECT_LE(submitted, after);
}

TEST(Small_CommandTimes, HaveNothingToSayOfACommandThatNeverRan)
{
    const Times times(new CommandTimes());
    EXPECT_EQ(times.get()->read().status(), Status::Unsupported);
}

TEST(Small_CommandTimes, KeepTheFailureToMakeAMark)
{
    RecordingContext context;
    const auto queue =
        InOrderQueue::create(context, 1, SushiSYCL::Runtime::MarkerTiming::Timed).value();
    const Times times(new CommandTimes());
    times.get()->note_marks(queue->mark(), Status::OutOfDeviceMemory);
    EXPECT_EQ(times.get()->read().status(), Status::OutOfDeviceMemory);
    times.get()->note_marks(Status::OutOfHostMemory, queue->mark());
    EXPECT_EQ(times.get()->read().status(), Status::OutOfHostMemory);
}

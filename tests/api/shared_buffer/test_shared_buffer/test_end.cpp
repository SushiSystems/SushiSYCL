/**************************************************************************/
/* test_end.cpp                                                           */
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
 * @file test_end.cpp
 * @brief Tests when a buffer nobody holds is destroyed.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/shared_buffer.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <utility>

#include <SushiSYCL/shared_buffer/host_access.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>

#include "api/shared_queue/recorded_shared_queue.hpp"
#include "counted_memory.hpp"
#include "held_buffer.hpp"
#include "recorded_command.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

/// @brief Has a queue whose device has not reached its commands, and a buffer one of them writes.
class Small_BufferEnd : public testing::Test
{
    protected:
        void SetUp() override
        {
            const BufferAccess access{buffer.get(), 0, 16, false, false, true};
            EventTicket ticket;
            ASSERT_EQ(give_command(*queue, {access}, ticket), Status::Ok);
        }

        MemoryCounts counts;
        RecordedSharedQueue queue{QueueOrder::InOrder};
        std::optional<RetiredObjects> retired{std::in_place};
        HeldBuffer buffer = hold_buffer(CountedMemory::request_for(counts, 16), *retired);
};

TEST_F(Small_BufferEnd, ComesAfterTheCommands)
{
    buffer.reset();
    retired->collect();
    EXPECT_EQ(counts.destroyed, 0);
    EXPECT_EQ(queue.recording().waits, 0);
    queue.recording().is_reached = true;
    retired->collect();
    EXPECT_EQ(counts.destroyed, 1);
}

TEST_F(Small_BufferEnd, ComesAtOnceWhenTheCommandsHaveEnded)
{
    queue.recording().is_reached = true;
    buffer.reset();
    EXPECT_EQ(counts.destroyed, 1);
}

TEST_F(Small_BufferEnd, WaitsForTheCommandsWhenMemoryIsNeeded)
{
    buffer.reset();
    EXPECT_TRUE(retired->collect_all());
    EXPECT_EQ(counts.destroyed, 1);
    EXPECT_FALSE(retired->collect_all());
}

TEST_F(Small_BufferEnd, IsPutOffWhileTheBufferWaitsForTheHost)
{
    MemoryCounts blocking_counts;
    HeldBuffer blocking = hold_buffer(CountedMemory::request_for(blocking_counts, 16), *retired);
    void* address = nullptr;
    auto held = HostAccess::begin({blocking.get(), 0, 16, true, false, true}, address).value();
    const BufferAccess behind_the_host{blocking.get(), 0, 16, false, true, false};
    const BufferAccess written{buffer.get(), 0, 16, false, false, true};
    EventTicket ticket;
    ASSERT_EQ(give_command(*queue, {behind_the_host, written}, ticket), Status::Ok);
    buffer.reset();
    EXPECT_FALSE(retired->collect_all());
    EXPECT_EQ(counts.destroyed, 0);
    held.reset();
    EXPECT_TRUE(retired->collect_all());
    EXPECT_EQ(counts.destroyed, 1);
}

TEST_F(Small_BufferEnd, WaitsForTheCommandsWhenNobodyKeepsTheBuffer)
{
    buffer.reset();
    retired.reset();
    EXPECT_EQ(counts.destroyed, 1);
}

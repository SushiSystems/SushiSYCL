/**************************************************************************/
/* test_command_accesses.cpp                                              */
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
 * @file test_command_accesses.cpp
 * @brief Tests what a command with buffers waits for and copies first.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/command_accesses.hpp>

#include <gtest/gtest.h>

#include <array>
#include <string>
#include <vector>

#include "api/shared_queue/recorded_shared_queue.hpp"
#include "counted_memory.hpp"
#include "held_buffer.hpp"
#include "recorded_command.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

using Calls = std::vector<std::string>;

/// @brief Has two queues and a buffer of 16 bytes that are on the host at first.
class Small_CommandAccesses : public testing::Test
{
    protected:
        /// @brief Returns the access that reads the bytes from @p begin to @p end.
        BufferAccess reads(std::size_t begin = 0, std::size_t end = 16) const
        {
            return {buffer.get(), begin, end - begin, false, true, false};
        }

        /// @brief Returns the access that writes those bytes and needs what they were.
        BufferAccess changes(std::size_t begin = 0, std::size_t end = 16) const
        {
            return {buffer.get(), begin, end - begin, false, true, true};
        }

        /// @brief Returns the access that writes those bytes, whatever they were.
        BufferAccess replaces(std::size_t begin = 0, std::size_t end = 16) const
        {
            return {buffer.get(), begin, end - begin, false, false, true};
        }

        /// @brief Returns the request for the buffer.
        BufferRequest request()
        {
            BufferRequest wanted = CountedMemory::request_for(counts, 16);
            wanted.host_data = data.data();
            return wanted;
        }

        MemoryCounts counts;
        std::array<unsigned char, 16> data{};
        RecordedSharedQueue queue{QueueOrder::InOrder};
        RecordedSharedQueue other{QueueOrder::OutOfOrder};
        RetiredObjects retired;
        HeldBuffer buffer = hold_buffer(request(), retired);
        EventTicket ticket;
};

TEST_F(Small_CommandAccesses, BringTheDataToTheDeviceOnce)
{
    ASSERT_EQ(give_command(*queue, {reads()}, ticket), Status::Ok);
    ASSERT_EQ(give_command(*queue, {reads()}, ticket), Status::Ok);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 16", "copy 1", "copy 1"}));
}

TEST_F(Small_CommandAccesses, BringOnlyTheBytesTheCommandUses)
{
    ASSERT_EQ(give_command(*queue, {reads(4, 8)}, ticket), Status::Ok);
    ASSERT_EQ(give_command(*queue, {reads(0, 8)}, ticket), Status::Ok);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "copy 1", "copy 4", "copy 1"}));
}

TEST_F(Small_CommandAccesses, BringNothingToACommandThatReplacesTheData)
{
    ASSERT_EQ(give_command(*queue, {replaces()}, ticket), Status::Ok);
    EXPECT_EQ(queue.recording().calls, Calls{"copy 1"});
}

TEST_F(Small_CommandAccesses, LeaveReadersOnOneDeviceBesideEachOther)
{
    ASSERT_EQ(give_command(*other, {replaces()}, ticket), Status::Ok);
    const std::uint32_t lane = ticket.lane;
    ASSERT_EQ(give_command(*other, {reads()}, ticket), Status::Ok);
    EXPECT_EQ(ticket.lane, lane);
    ASSERT_EQ(give_command(*other, {reads()}, ticket), Status::Ok);
    ASSERT_EQ(give_command(*other, {changes()}, ticket), Status::Ok);
    EXPECT_EQ(other.recording().synchronisations, 0);
}

TEST_F(Small_CommandAccesses, MoveDataBetweenDevicesByWayOfTheHost)
{
    ASSERT_EQ(give_command(*queue, {replaces()}, ticket), Status::Ok);
    ASSERT_EQ(give_command(*other, {reads()}, ticket), Status::Ok);
    EXPECT_EQ(queue.recording().calls,
              (Calls{"copy 1", "record 1", "wait for 1", "copy 16", "record 2"}));
    EXPECT_EQ(other.recording().calls, (Calls{"wait for 2", "copy 16", "copy 1"}));
}

TEST_F(Small_CommandAccesses, EnterNoCommandThatWasNotGiven)
{
    {
        const std::vector<BufferAccess> accesses{replaces()};
        ASSERT_TRUE(buffer->place(&queue->device()));
        ASSERT_TRUE(CommandAccesses::begin(*queue, accesses, {}));
    }
    ASSERT_EQ(give_command(*queue, {reads()}, ticket), Status::Ok);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 16", "copy 1"}));
}

TEST_F(Small_CommandAccesses, TakeABufferThatIsNamedTwice)
{
    ASSERT_EQ(give_command(*queue, {reads(0, 8), replaces(8, 16), reads(0, 4)}, ticket),
              Status::Ok);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 8", "copy 1"}));
}

TEST_F(Small_CommandAccesses, SayThatATransferFailed)
{
    ASSERT_TRUE(buffer->place(&queue->device()));
    queue.recording().answers = {Status::DeviceLost};
    EXPECT_EQ(give_command(*queue, {reads()}, ticket), Status::DeviceLost);
}

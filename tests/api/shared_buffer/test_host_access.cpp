/**************************************************************************/
/* test_host_access.cpp                                                   */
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
 * @file test_host_access.cpp
 * @brief Tests when the host gets the data of a buffer and who waits for it.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/host_access.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "api/shared_queue/recorded_shared_queue.hpp"
#include "counted_memory.hpp"
#include "held_buffer.hpp"
#include "recorded_command.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

using Calls = std::vector<std::string>;

/// @brief Has a queue and a buffer of 4 bytes that hold 1, 2, 3 and 4.
class Small_HostAccess : public testing::Test
{
    protected:
        /// @brief Returns an access to all bytes, on the host or for a command.
        BufferAccess all(bool is_on_host, bool needs_data, bool writes) const
        {
            return {buffer.get(), 0, 4, is_on_host, needs_data, writes};
        }

        /// @brief Begins an access of the host.
        std::unique_ptr<HostAccess> begin(bool writes)
        {
            auto begun = HostAccess::begin(all(true, true, writes), address);
            return begun ? std::move(begun).value() : nullptr;
        }

        /// @brief Returns the request for the buffer.
        BufferRequest request()
        {
            BufferRequest wanted = CountedMemory::request_for(counts, 4);
            wanted.read_only = data;
            return wanted;
        }

        const unsigned char data[4] = {1, 2, 3, 4};
        MemoryCounts counts;
        RecordedSharedQueue queue{QueueOrder::InOrder};
        RetiredBuffers retired;
        HeldBuffer buffer = hold_buffer(request(), retired);
        EventTicket ticket;
        void* address = nullptr;
};

TEST_F(Small_HostAccess, CopiesDataNobodyMayWriteBeforeTheHostGetsIt)
{
    const auto held = begin(true);
    ASSERT_NE(held, nullptr);
    auto* const bytes = static_cast<unsigned char*>(address);
    EXPECT_NE(address, static_cast<const void*>(data));
    EXPECT_EQ(bytes[2], 3);
    bytes[2] = 9;
    EXPECT_EQ(data[2], 3);
}

TEST_F(Small_HostAccess, WaitsForTheCommandThatWrites)
{
    ASSERT_EQ(give_command(*queue, {all(false, false, true)}, ticket), Status::Ok);
    ASSERT_NE(begin(false), nullptr);
    EXPECT_EQ(queue.recording().calls,
              (Calls{"copy 1", "record 1", "wait for 1", "copy 4", "record 2"}));
    EXPECT_EQ(queue.recording().waits, 1);
}

TEST_F(Small_HostAccess, HoldsBackACommandUntilItsEnd)
{
    auto held = begin(true);
    ASSERT_EQ(give_command(*queue, {all(false, true, false)}, ticket), Status::Ok);
    EXPECT_EQ(queue.recording().calls, Calls{});
    held.reset();
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "copy 1"}));
}

TEST_F(Small_HostAccess, LetsACommandReadWhatTheHostReads)
{
    ASSERT_EQ(give_command(*queue, {all(false, true, false)}, ticket), Status::Ok);
    const auto held = begin(false);
    ASSERT_EQ(give_command(*queue, {all(false, true, false)}, ticket), Status::Ok);
    EXPECT_EQ(queue.recording().calls, (Calls{"copy 4", "copy 1", "copy 1"}));
}

TEST_F(Small_HostAccess, DoesNotWaitForAnotherAccessOfTheHost)
{
    const auto first = begin(true);
    static_cast<unsigned char*>(address)[0] = 7;
    ASSERT_NE(begin(true), nullptr);
    EXPECT_EQ(static_cast<unsigned char*>(address)[0], 7);
}

TEST_F(Small_HostAccess, KeepsTheBuffer)
{
    auto held = begin(false);
    buffer.reset();
    EXPECT_EQ(counts.destroyed, 0);
    held.reset();
    EXPECT_EQ(counts.destroyed, 1);
}

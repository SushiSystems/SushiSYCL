/**************************************************************************/
/* test_mutex.cpp                                                         */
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
 * @file test_mutex.cpp
 * @brief Tests what a program and commands see of a buffer behind a mutex.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/shared_buffer.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <mutex>
#include <span>
#include <vector>

#include <SushiSYCL/shared_buffer/command_accesses.hpp>
#include <SushiSYCL/shared_buffer/host_access.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

#include "counted_memory.hpp"
#include "held_buffer.hpp"
#include "kept_contents.hpp"
#include "program_mutex.hpp"
#include "separate_device.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::CopyCommand;
using namespace SushiSYCL::Api;

using Numbers = std::vector<int>;

/// @brief Has two buffers of 4 numbers of the program behind one mutex, and a device with a memory
/// of its own.
class Medium_BufferMutex : public testing::Test
{
    protected:
        /// @brief Makes a buffer over @p numbers, which leaves its data there; @p kept outlives it.
        HeldBuffer buffer_over(Numbers& numbers, KeptContents& kept)
        {
            kept.destination = numbers.data();
            kept.size = size_of(numbers);
            BufferRequest request = CountedMemory::request_for(counts, size_of(numbers));
            request.host_data = numbers.data();
            request.is_memory_lent = true;
            request.final_data = kept.callbacks();
            return HeldBuffer(new SharedBuffer(request, retired, keeper));
        }

        /// @brief Counts the bytes of @p numbers.
        static std::size_t size_of(const Numbers& numbers)
        {
            return numbers.size() * sizeof(int);
        }

        /// @brief Lets a command of the device overwrite the data of @p buffer with `written`.
        void write(SharedBuffer& buffer)
        {
            void* const address = buffer.place(&device.queue().device()).value();
            give({&buffer, 0, size_of(written), false, false, true},
                 {address, written.data(), size_of(written)});
        }

        /// @brief Returns the data of @p buffer as a command of the device sees it.
        Numbers read(SharedBuffer& buffer)
        {
            Numbers seen(4);
            void* const address = buffer.place(&device.queue().device()).value();
            give({&buffer, 0, size_of(seen), false, true, false},
                 {seen.data(), address, size_of(seen)});
            EXPECT_EQ(device.queue().wait(ticket), Status::Ok);
            return seen;
        }

        // The device reads it after `write` has returned.
        const Numbers written{9, 8, 7, 6};
        Numbers numbers{1, 2, 3, 4};
        Numbers others{5, 6, 7, 8};
        ProgramMutex mutex;
        MemoryCounts counts;
        KeptContents kept;
        KeptContents other_kept;
        const SeparateDevice device{QueueOrder::InOrder};
        RetiredObjects retired;
        std::shared_ptr<MutexKeeper> keeper = std::make_shared<MutexKeeper>(mutex.callbacks());
        HeldBuffer buffer = buffer_over(numbers, kept);
        HeldBuffer other = buffer_over(others, other_kept);
        EventTicket ticket;

    private:
        /// @brief Gives the device @p copy, which has the access @p access.
        void give(const BufferAccess& access, const CopyCommand& copy)
        {
            const auto begun = CommandAccesses::begin(device.queue(), std::span(&access, 1), {});
            ASSERT_TRUE(begun);
            ASSERT_EQ(device.queue().issue(copy, begun.value()->dependencies(), ticket),
                      Status::Ok);
            begun.value()->enter(ticket);
        }
};

TEST_F(Medium_BufferMutex, GivesTheProgramWhatACommandWrote)
{
    write(*buffer);
    write(*other);
    {
        const std::scoped_lock program(mutex);
        EXPECT_EQ(numbers, written);
        EXPECT_EQ(others, written);
    }
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_EQ(other->end(), Status::Ok);
}

TEST_F(Medium_BufferMutex, GivesACommandWhatTheProgramWrote)
{
    write(*buffer);
    {
        const std::scoped_lock program(mutex);
        numbers[1] = 50;
    }
    EXPECT_EQ(read(*buffer), (Numbers{9, 50, 7, 6}));
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_EQ(other->end(), Status::Ok);
}

TEST_F(Medium_BufferMutex, StaysLockedDuringAnAccessOfTheHost)
{
    void* address = nullptr;
    auto held = HostAccess::begin({buffer.get(), 0, 16, true, true, true}, address).value();
    EXPECT_EQ(address, numbers.data());
    EXPECT_TRUE(mutex.is_taken());
    held.reset();
    {
        const std::scoped_lock program(mutex);
    }
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_EQ(other->end(), Status::Ok);
}

TEST_F(Medium_BufferMutex, IsFreeAtTheEndOfTheBuffers)
{
    write(*buffer);
    const std::weak_ptr<MutexKeeper> watched = keeper;
    keeper.reset();
    EXPECT_EQ(other->end(), Status::Ok);
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_TRUE(watched.expired());
    EXPECT_EQ(numbers, written);
}

TEST_F(Medium_BufferMutex, IsNotNeededToEndAnUnusedBuffer)
{
    const std::scoped_lock program(mutex);
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_EQ(other->end(), Status::Ok);
}

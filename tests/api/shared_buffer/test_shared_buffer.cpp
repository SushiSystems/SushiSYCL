/**************************************************************************/
/* test_shared_buffer.cpp                                                 */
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
 * @file test_shared_buffer.cpp
 * @brief Tests a buffer over devices with a memory of their own.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/shared_buffer.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <memory>
#include <numeric>
#include <thread>
#include <vector>

#include <SushiSYCL/shared_buffer/retired_buffers.hpp>

#include "api/shared_queue/recorded_shared_queue.hpp"
#include "counted_memory.hpp"
#include "held_buffer.hpp"
#include "kept_contents.hpp"
#include "number_history.hpp"
#include "recorded_command.hpp"
#include "separate_device.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

using Number = NumberHistory::Number;

namespace
{
    /// @brief Returns @p count numbers from @p first on.
    std::vector<Number> numbers_from(Number first, std::size_t count)
    {
        std::vector<Number> numbers(count);
        std::iota(numbers.begin(), numbers.end(), first);
        return numbers;
    }

    /// @brief Returns the request for a buffer that uses the memory of @p numbers and leaves its
    /// data there.
    BufferRequest request_over(std::vector<Number>& numbers, MemoryCounts& counts,
                               KeptContents& kept)
    {
        const std::size_t size = numbers.size() * sizeof(Number);
        kept.destination = numbers.data();
        kept.size = size;
        BufferRequest request = CountedMemory::request_for(counts, size);
        request.host_data = numbers.data();
        request.is_memory_lent = true;
        request.final_data = kept.callbacks();
        return request;
    }
} // namespace

TEST(Medium_SharedBuffer, KeepsItsDataRightOnTwoDevicesAndTheHost)
{
    MemoryCounts counts;
    KeptContents kept;
    std::vector<Number> numbers = numbers_from(0, 128);
    const SeparateDevice first(QueueOrder::InOrder);
    const SeparateDevice second(QueueOrder::OutOfOrder);
    RetiredBuffers retired;
    const HeldBuffer buffer = hold_buffer(request_over(numbers, counts, kept), retired);
    NumberHistory history(*buffer, 0, numbers, 1);
    history.run(1500, {&first.queue(), &second.queue()});
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_EQ(history.mistakes(), 0);
    EXPECT_EQ(numbers, history.expected());
    EXPECT_EQ(kept.written, 1);
}

TEST(Medium_SharedBuffer, LetsThreadsUsePartsOfItAtOnce)
{
    constexpr std::size_t K_THREADS = 4;
    constexpr std::size_t K_PART = 32;
    MemoryCounts counts;
    KeptContents kept;
    std::vector<Number> numbers = numbers_from(0, K_THREADS * K_PART);
    const SeparateDevice first(QueueOrder::InOrder);
    const SeparateDevice second(QueueOrder::OutOfOrder);
    RetiredBuffers retired;
    const HeldBuffer buffer = hold_buffer(request_over(numbers, counts, kept), retired);
    std::vector<NumberHistory> histories;
    for (std::size_t part = 0; part < K_THREADS; ++part)
    {
        const std::size_t begin = part * K_PART;
        histories.emplace_back(*buffer, begin, numbers_from(static_cast<Number>(begin), K_PART),
                               static_cast<unsigned int>(part));
    }
    {
        std::vector<std::jthread> threads;
        for (NumberHistory& history : histories)
        {
            threads.emplace_back(
                [&history, &first, &second]
                {
                    history.run(300, {&first.queue(), &second.queue()});
                });
        }
    }
    EXPECT_EQ(buffer->end(), Status::Ok);
    std::vector<Number> expected;
    int mistakes = 0;
    for (const NumberHistory& history : histories)
    {
        expected.insert(expected.end(), history.expected().begin(), history.expected().end());
        mistakes += history.mistakes();
    }
    EXPECT_EQ(mistakes, 0);
    EXPECT_EQ(numbers, expected);
}

TEST(Small_SharedBuffer, HandsNothingOverWhenNobodyHasWrittenIt)
{
    MemoryCounts counts;
    KeptContents kept;
    std::vector<Number> numbers(4);
    RecordedSharedQueue queue(QueueOrder::InOrder);
    RetiredBuffers retired;
    HeldBuffer buffer = hold_buffer(request_over(numbers, counts, kept), retired);
    EventTicket ticket;
    ASSERT_EQ(give_command(*queue, {{buffer.get(), 0, 16, false, true, false}}, ticket),
              Status::Ok);
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_EQ(kept.written, 0);
    EXPECT_EQ(queue.recording().waits, 1);
}

TEST(Small_SharedBuffer, WaitsForNobodyWhenItsDataGoesNowhere)
{
    MemoryCounts counts;
    RecordedSharedQueue queue(QueueOrder::InOrder);
    RetiredBuffers retired;
    HeldBuffer buffer = hold_buffer(CountedMemory::request_for(counts, 16), retired);
    EventTicket ticket;
    ASSERT_EQ(give_command(*queue, {{buffer.get(), 0, 16, false, false, true}}, ticket),
              Status::Ok);
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_EQ(queue.recording().waits, 0);
}

TEST(Small_SharedBuffer, HandsItsDataToTheNewestDestination)
{
    MemoryCounts counts;
    KeptContents kept;
    KeptContents newest;
    std::vector<Number> numbers(4);
    std::array<Number, 4> other{};
    RetiredBuffers retired;
    RecordedSharedQueue queue(QueueOrder::InOrder);
    HeldBuffer buffer = hold_buffer(request_over(numbers, counts, kept), retired);
    newest.destination = other.data();
    newest.size = sizeof(other);
    {
        FinalData final_data(newest.callbacks());
        buffer->swap_final_data(final_data);
    }
    EXPECT_EQ(kept.destroyed, 1);
    EventTicket ticket;
    ASSERT_EQ(give_command(*queue, {{buffer.get(), 0, 16, false, false, true}}, ticket),
              Status::Ok);
    EXPECT_EQ(buffer->end(), Status::Ok);
    EXPECT_EQ(kept.written, 0);
    EXPECT_EQ(newest.written, 1);
}

TEST(Small_SharedBuffer, FreesRetiredBuffersForACopyThatFindsNoMemory)
{
    MemoryCounts counts;
    RecordedSharedQueue queue(QueueOrder::InOrder);
    RetiredBuffers retired;
    HeldBuffer old = hold_buffer(CountedMemory::request_for(counts, 16), retired);
    const HeldBuffer fresh = hold_buffer(CountedMemory::request_for(counts, 16), retired);
    EventTicket ticket;
    ASSERT_EQ(give_command(*queue, {{old.get(), 0, 16, false, false, true}}, ticket), Status::Ok);
    queue.recording().most_allocations = 1;
    EXPECT_EQ(fresh->place(&queue->device()).status(), Status::OutOfDeviceMemory);
    old.reset();
    EXPECT_TRUE(fresh->place(&queue->device()));
    EXPECT_EQ(counts.destroyed, 1);
}

TEST(Small_SharedBuffer, SaysWhetherACommandOnlyWaitsForTheHost)
{
    MemoryCounts counts;
    RecordedSharedQueue queue(QueueOrder::InOrder);
    RetiredBuffers retired;
    const HeldBuffer buffer = hold_buffer(CountedMemory::request_for(counts, 16), retired);
    EXPECT_TRUE(buffer->is_unused());
    EventTicket ticket;
    ASSERT_EQ(give_command(*queue, {{buffer.get(), 0, 16, false, false, true}}, ticket),
              Status::Ok);
    EXPECT_FALSE(buffer->is_unused());
    EXPECT_FALSE(buffer->is_held());
}

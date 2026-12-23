/**************************************************************************/
/* test_buffer_copies.cpp                                                 */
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
 * @file test_buffer_copies.cpp
 * @brief Tests where the copies of a buffer are.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/buffer_copies.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include "api/shared_queue/recorded_shared_queue.hpp"
#include "counted_memory.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Small_BufferCopies, GiveEachDeviceAMemoryOfItsOwn)
{
    MemoryCounts counts;
    const RecordedSharedQueue first(QueueOrder::InOrder);
    const RecordedSharedQueue second(QueueOrder::InOrder);
    const BufferRequest request = CountedMemory::request_for(counts, 16);
    BufferCopies copies(request);
    copies.take_over(request.host_memory);
    EXPECT_EQ(copies.memory_of(nullptr), K_HOST_MEMORY);
    EXPECT_EQ(copies.memory_of(&first->device()), K_FIRST_DEVICE_MEMORY);
    EXPECT_EQ(copies.memory_of(&second->device()), K_FIRST_DEVICE_MEMORY + 1);
    EXPECT_EQ(copies.memory_of(&first->device()), K_FIRST_DEVICE_MEMORY);
}

TEST(Small_BufferCopies, LetADeviceWorkInTheMemoryOfTheHost)
{
    MemoryCounts counts;
    const BufferRequest request = CountedMemory::request_for(counts, 16);
    BufferCopies copies(request);
    copies.take_over(request.host_memory);
    QueueDevice device;
    device.shares_host_memory = true;
    EXPECT_EQ(copies.memory_of(&device), K_HOST_MEMORY);
}

TEST(Small_BufferCopies, AllocateACopyOnceAtItsFirstUse)
{
    MemoryCounts counts;
    const RecordedSharedQueue queue(QueueOrder::InOrder);
    {
        const BufferRequest request = CountedMemory::request_for(counts, 16);
        BufferCopies copies(request);
        copies.take_over(request.host_memory);
        const MemoryId device = copies.memory_of(&queue->device());
        EXPECT_EQ(copies.find(device), nullptr);
        EXPECT_EQ(counts.allocated, 0);
        void* const on_host = copies.place(K_HOST_MEMORY).value();
        void* const on_device = copies.place(device).value();
        EXPECT_NE(on_host, on_device);
        EXPECT_EQ(copies.place(K_HOST_MEMORY).value(), on_host);
        EXPECT_EQ(copies.place(device).value(), on_device);
        EXPECT_EQ(copies.find(device), on_device);
        EXPECT_EQ(counts.allocated, 1);
    }
    EXPECT_EQ(counts.destroyed, 1);
}

TEST(Small_BufferCopies, UseTheMemoryOfTheProgram)
{
    MemoryCounts counts;
    int data = 0;
    const int constant = 0;
    BufferRequest request = CountedMemory::request_for(counts, sizeof(int));
    request.host_data = &data;
    request.read_only = &constant;
    BufferCopies copies(request);
    copies.take_over(request.host_memory);
    EXPECT_EQ(copies.place(K_HOST_MEMORY).value(), &data);
    EXPECT_EQ(copies.find(K_READ_ONLY_MEMORY), &constant);
    EXPECT_EQ(counts.allocated, 0);
}

TEST(Small_BufferCopies, SayThatADeviceIsFull)
{
    MemoryCounts counts;
    RecordedSharedQueue queue(QueueOrder::InOrder);
    queue.recording().most_allocations = 0;
    const BufferRequest request = CountedMemory::request_for(counts, 16);
    BufferCopies copies(request);
    copies.take_over(request.host_memory);
    EXPECT_EQ(copies.place(copies.memory_of(&queue->device())).status(), Status::OutOfDeviceMemory);
}

TEST(Small_BufferCopies, AllocateNothingForNoBytes)
{
    MemoryCounts counts;
    const BufferRequest request = CountedMemory::request_for(counts, 0);
    BufferCopies copies(request);
    copies.take_over(request.host_memory);
    EXPECT_EQ(copies.place(K_HOST_MEMORY).value(), nullptr);
    EXPECT_EQ(counts.allocated, 0);
}

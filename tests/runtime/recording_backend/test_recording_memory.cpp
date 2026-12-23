/**************************************************************************/
/* test_recording_memory.cpp                                              */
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
 * @file test_recording_memory.cpp
 * @brief Tests what the memory knows of its allocations and when it runs out.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

using namespace SushiSYCL::RecordingBackend;
using SushiSYCL::Status;
using SushiSYCL::Runtime::MemoryKind;

TEST(Small_RecordingMemory, KnowsTheAllocationAPointerLiesIn)
{
    const Recording recording;
    RecordingMemory memory(recording);
    auto* const bytes = static_cast<std::byte*>(memory.allocate(MemoryKind::Shared, 8, 0).value());
    const auto found = memory.describe(bytes + 7);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->base, bytes);
    EXPECT_EQ(found->size, 8U);
    EXPECT_EQ(found->kind, MemoryKind::Shared);
    EXPECT_FALSE(memory.describe(bytes + 8));
}

TEST(Small_RecordingMemory, AlignsWhatItAllocates)
{
    const Recording recording;
    RecordingMemory memory(recording);
    for (int allocation = 0; allocation < 8; ++allocation)
    {
        void* const pointer = memory.allocate(MemoryKind::Device, 8, 4096).value();
        EXPECT_EQ(reinterpret_cast<std::uintptr_t>(pointer) % 4096, 0U);
        EXPECT_EQ(memory.describe(pointer)->base, pointer);
    }
}

TEST(Small_RecordingMemory, RunsOutWhereTheRecordingSays)
{
    Recording recording;
    recording.most_allocations = 1;
    RecordingMemory memory(recording);
    void* const pointer = memory.allocate(MemoryKind::Device, 8, 0).value();
    EXPECT_EQ(memory.allocate(MemoryKind::Device, 8, 0).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(memory.release(pointer), Status::Ok);
    EXPECT_TRUE(memory.allocate(MemoryKind::Device, 8, 0));
}

TEST(Small_RecordingMemory, RefusesToFreeWhatItDoesNotHold)
{
    const Recording recording;
    RecordingMemory memory(recording);
    void* const pointer = memory.allocate(MemoryKind::Host, 8, 0).value();
    EXPECT_EQ(memory.release(pointer), Status::Ok);
    EXPECT_EQ(memory.release(pointer), Status::BackendFailure);
    EXPECT_EQ(memory.live(), 0U);
}

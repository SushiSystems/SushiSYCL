/**************************************************************************/
/* test_memory.cpp                                                        */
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
 * @file test_memory.cpp
 * @brief Tests the USM of a GPU over a driver that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_device.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include <SushiLog/log/log_capture.hpp>
#include <SushiSYCL/usm/ordered_memory.hpp>

#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    using Calls = std::vector<std::string>;
} // namespace

TEST(Small_GpuMemory, AsksTheDriverForWhatIsAskedOfIt)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    void* const pointer = context->memory().allocate(MemoryKind::Shared, 100, 0).value();
    const auto found = context->memory().describe(pointer);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->kind, MemoryKind::Shared);
    EXPECT_EQ(found->size, 100U);
    EXPECT_EQ(context->memory().release(pointer), Status::Ok);
    EXPECT_FALSE(context->memory().describe(pointer));
    EXPECT_EQ(record.calls, (Calls{"allocate 100", "release 1"}));
}

TEST(Small_GpuMemory, AlignsInsideALargerBlockAndFreesTheBlock)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    void* const pointer = context->memory().allocate(MemoryKind::Device, 8, 512).value();
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(pointer) % 512, 0U);
    EXPECT_EQ(context->memory().release(pointer), Status::Ok);
    // The driver aligns to 64 bytes, so 448 more hold an address that fits.
    EXPECT_EQ(record.calls, (Calls{"allocate 456", "release 1"}));
}

TEST(Small_GpuMemory, GivesAnAllocationOfNoBytesAPointer)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    EXPECT_NE(context->memory().allocate(MemoryKind::Host, 0, 0).value(), nullptr);
    EXPECT_EQ(record.calls, (Calls{"allocate 1"}));
}

TEST(Small_GpuMemory, RefusesASizeNoBlockCanHold)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const SushiLog::LogCapture capture;
    EXPECT_EQ(context->memory()
                  .allocate(MemoryKind::Device, std::numeric_limits<std::size_t>::max(), 4096)
                  .status(),
              Status::OutOfDeviceMemory);
    EXPECT_EQ(record.calls, Calls{});
}

TEST(Small_GpuMemory, RefusesToFreeWhatItDidNotAllocate)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const SushiLog::LogCapture capture;
    int other = 0;
    EXPECT_EQ(context->memory().release(&other), Status::BackendFailure);
    EXPECT_EQ(record.calls, Calls{});
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_GpuMemory, FreesWhatIsLeftBeforeTheDriverCloses)
{
    DriverRecord record;
    std::unique_ptr<Context> context = open_recorded(record);
    static_cast<void>(context->memory().allocate(MemoryKind::Device, 8, 0).value());
    context.reset();
    EXPECT_EQ(record.calls, (Calls{"allocate 8", "release 1", "close"}));
}

TEST(Small_GpuOrderedMemory, AllocatesAndFreesOnTheStream)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    auto* const memory = context->capability<OrderedMemoryCapability>();
    ASSERT_NE(memory, nullptr);
    record.calls.clear();
    void* const pointer = memory->allocate(*stream, 32, 0).value();
    EXPECT_TRUE(context->memory().describe(pointer));
    EXPECT_EQ(memory->release(*stream, pointer), Status::Ok);
    EXPECT_EQ(record.calls, (Calls{"allocate_ordered 32", "release_ordered 1"}));
}

TEST(Small_GpuOrderedMemory, IsNotOfferedByADeviceWithoutMemoryPools)
{
    DriverRecord record;
    record.has_memory_pools = false;
    const std::unique_ptr<Context> context = open_recorded(record);
    EXPECT_EQ(context->capability<OrderedMemoryCapability>(), nullptr);
}

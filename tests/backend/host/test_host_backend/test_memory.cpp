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
 * @brief Tests the USM of the host device.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

#include <SushiLog/log/log_capture.hpp>

#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Returns the address of @p pointer as a number.
    std::uintptr_t address_of(const void* pointer)
    {
        return reinterpret_cast<std::uintptr_t>(pointer);
    }
} // namespace

TEST(Medium_HostMemory, AlignsTo64BytesOrToWhatIsAsked)
{
    const std::unique_ptr<Context> context = open_host(1);
    Memory& memory = context->memory();
    void* const plain = memory.allocate(MemoryKind::Device, 3, 0).value();
    void* const page = memory.allocate(MemoryKind::Shared, 3, 4096).value();
    EXPECT_EQ(address_of(plain) % 64, 0U);
    EXPECT_EQ(address_of(page) % 4096, 0U);
    EXPECT_EQ(memory.release(plain), Status::Ok);
    EXPECT_EQ(memory.release(page), Status::Ok);
}

TEST(Medium_HostMemory, GivesAnAllocationOfNoBytesAPointerOfItsOwn)
{
    const std::unique_ptr<Context> context = open_host(1);
    Memory& memory = context->memory();
    void* const first = memory.allocate(MemoryKind::Host, 0, 0).value();
    void* const second = memory.allocate(MemoryKind::Host, 0, 0).value();
    EXPECT_NE(first, nullptr);
    EXPECT_NE(first, second);
}

TEST(Medium_HostMemory, DescribesTheAllocationAPointerPointsInto)
{
    const std::unique_ptr<Context> context = open_host(1);
    Memory& memory = context->memory();
    auto* const base = static_cast<std::byte*>(memory.allocate(MemoryKind::Shared, 100, 0).value());
    const std::optional<PointerInfo> inside = memory.describe(base + 99);
    ASSERT_TRUE(inside);
    EXPECT_EQ(inside->kind, MemoryKind::Shared);
    EXPECT_EQ(inside->base, base);
    EXPECT_EQ(inside->size, 100U);
    EXPECT_FALSE(memory.describe(base + 100));
}

TEST(Medium_HostMemory, KnowsNothingOfAPointerItFreedOrNeverGave)
{
    const std::unique_ptr<Context> context = open_host(1);
    Memory& memory = context->memory();
    void* const pointer = memory.allocate(MemoryKind::Device, 16, 0).value();
    ASSERT_EQ(memory.release(pointer), Status::Ok);
    const int local = 0;
    EXPECT_FALSE(memory.describe(pointer));
    EXPECT_FALSE(memory.describe(&local));
}

TEST(Medium_HostMemory, RefusesMoreThanTheMachineHolds)
{
    const SushiLog::LogCapture capture;
    const std::unique_ptr<Context> context = open_host(1);
    EXPECT_EQ(context->memory().allocate(MemoryKind::Device, K_TEST_MEMORY + 1, 0).status(),
              Status::OutOfHostMemory);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Medium_HostMemory, RefusesToFreeWhatItNeverGave)
{
    const SushiLog::LogCapture capture;
    const std::unique_ptr<Context> context = open_host(1);
    int local = 0;
    EXPECT_EQ(context->memory().release(&local), Status::BackendFailure);
    EXPECT_EQ(capture.records().size(), 1U);
}

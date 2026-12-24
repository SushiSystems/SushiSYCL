/**************************************************************************/
/* test_allocation_table.cpp                                              */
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
 * @file test_allocation_table.cpp
 * @brief Tests the table of a context's USM allocations.
 * @author Mustafa Garip
 * @see tests/backend/allocation_table/README.md
 */

#include <SushiSYCL/allocation_table/allocation_table.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <optional>

using SushiSYCL::Runtime::AllocationTable;
using SushiSYCL::Runtime::MemoryKind;
using SushiSYCL::Runtime::PointerInfo;

namespace
{
    using Table = AllocationTable<int>;
} // namespace

TEST(Small_AllocationTable, FindsTheAllocationOfAPointerInsideIt)
{
    std::array<std::byte, 64> memory{};
    Table table;
    table.add(memory.data(), {7, memory.size(), MemoryKind::Shared});
    const std::optional<PointerInfo> found = table.find(memory.data() + 63);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->base, memory.data());
    EXPECT_EQ(found->size, 64U);
    EXPECT_EQ(found->kind, MemoryKind::Shared);
}

TEST(Small_AllocationTable, FindsNothingBeforeAndBehindAnAllocation)
{
    std::array<std::byte, 64> memory{};
    Table table;
    table.add(memory.data() + 16, {7, 16, MemoryKind::Device});
    EXPECT_FALSE(table.find(memory.data() + 15));
    EXPECT_FALSE(table.find(memory.data() + 32));
}

TEST(Small_AllocationTable, FindsAnAllocationOfNoBytesByItsStart)
{
    std::array<std::byte, 2> memory{};
    Table table;
    table.add(memory.data(), {7, 0, MemoryKind::Host});
    EXPECT_TRUE(table.find(memory.data()));
    EXPECT_FALSE(table.find(memory.data() + 1));
}

TEST(Small_AllocationTable, HandsAnAllocationOutOnce)
{
    std::array<std::byte, 8> memory{};
    Table table;
    table.add(memory.data(), {7, memory.size(), MemoryKind::Device});
    EXPECT_FALSE(table.take(memory.data() + 1));
    const std::optional<Table::Entry> taken = table.take(memory.data());
    ASSERT_TRUE(taken);
    EXPECT_EQ(taken->block, 7);
    EXPECT_FALSE(table.take(memory.data()));
}

TEST(Small_AllocationTable, HandsOutWhatIsLeftUntilItIsEmpty)
{
    std::array<std::byte, 2> memory{};
    Table table;
    table.add(memory.data(), {1, 1, MemoryKind::Device});
    table.add(memory.data() + 1, {2, 1, MemoryKind::Device});
    EXPECT_TRUE(table.take_any());
    EXPECT_TRUE(table.take_any());
    EXPECT_FALSE(table.take_any());
}

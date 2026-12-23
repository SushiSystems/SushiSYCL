/**************************************************************************/
/* test_local_memory.cpp                                                  */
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
 * @file test_local_memory.cpp
 * @brief Tests the memory that groups share.
 * @author Mustafa Garip
 * @see tests/backend/work_group_runner/README.md
 */

#include <SushiSYCL/work_group_runner/local_memory.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

#include <SushiSYCL/target_contract/local_alignment.hpp>

using SushiSYCL::K_DYNAMIC_LOCAL_ALIGNMENT;
using SushiSYCL::HostBackend::LocalBlock;
using SushiSYCL::HostBackend::StaticLocalMemory;

TEST(Small_LocalBlock, GrowsAndNeverShrinks)
{
    LocalBlock block;
    void* const small = block.reserve(100);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(small) % K_DYNAMIC_LOCAL_ALIGNMENT, 0U);
    EXPECT_EQ(block.reserve(50), small);
    void* const large = block.reserve(100000);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(large) % K_DYNAMIC_LOCAL_ALIGNMENT, 0U);
    EXPECT_GE(block.size(), 100000U);
    EXPECT_EQ(block.reserve(100), large);
}

TEST(Small_StaticLocalMemory, GivesTheSamePieceForTheSameCall)
{
    StaticLocalMemory memory;
    void* const first = memory.piece(0, 24, 8);
    void* const second = memory.piece(1, 24, 8);
    EXPECT_NE(first, second);
    EXPECT_EQ(memory.piece(0, 24, 8), first);
    EXPECT_EQ(memory.piece(1, 24, 8), second);
}

TEST(Small_StaticLocalMemory, KeepsPiecesApartAndAligned)
{
    StaticLocalMemory memory;
    std::vector<std::pair<std::uintptr_t, std::uintptr_t>> pieces;
    for (std::uint32_t call = 0; call < 200; ++call)
    {
        const std::size_t size = 1 + call * 97 % 3000;
        const std::size_t alignment = std::size_t{1} << call % 10;
        void* const piece = memory.piece(call, size, alignment);
        std::memset(piece, 0xff, size);
        const auto first = reinterpret_cast<std::uintptr_t>(piece);
        EXPECT_EQ(first % alignment, 0U);
        pieces.emplace_back(first, first + size);
    }
    std::ranges::sort(pieces);
    for (std::size_t index = 1; index < pieces.size(); ++index)
    {
        EXPECT_LE(pieces[index - 1].second, pieces[index].first);
    }
}

TEST(Small_StaticLocalMemory, ServesTheNextGroupWithTheSameBytes)
{
    StaticLocalMemory memory;
    void* const piece = memory.piece(0, 512, 16);
    memory.clear();
    EXPECT_EQ(memory.piece(0, 512, 16), piece);
}

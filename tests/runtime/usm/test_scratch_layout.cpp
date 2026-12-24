/**************************************************************************/
/* test_scratch_layout.cpp                                                */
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
 * @file test_scratch_layout.cpp
 * @brief Tests where the parts of a block of borrowed memory are.
 * @author Mustafa Garip
 * @see tests/runtime/usm/README.md
 */

#include <SushiSYCL/usm/scratch_layout.hpp>

#include <gtest/gtest.h>

#include <cstddef>

using namespace SushiSYCL::Runtime;

static_assert(scratch_aligned(0) == 0);
static_assert(scratch_aligned(1) == 64);
static_assert(scratch_aligned(64) == 64);
static_assert(scratch_size(0, 0) == 0);
static_assert(scratch_size(16, 1) == 128, "Sixteen counters fill 64 bytes, and a byte takes 64.");
static_assert(scratch_size(17, 0) == 128, "Seventeen counters do not fit in 64 bytes.");

TEST(Small_ScratchLayout, PutsTheBytesBehindTheCountersAtAnAlignedPlace)
{
    alignas(K_SCRATCH_ALIGNMENT) std::byte memory[256];
    const ScratchBlock block = scratch_block(memory, 17);
    EXPECT_EQ(static_cast<void*>(block.counters), memory);
    EXPECT_EQ(block.bytes, memory + 128);
}

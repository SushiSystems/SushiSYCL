/**************************************************************************/
/* test_kernels.cpp                                                       */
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
 * @file test_kernels.cpp
 * @brief Tests fills that need a kernel.
 * @author Mustafa Garip
 * @see tests/direct/memory_commands/README.md
 */

#include <SushiSYCL/memory_commands/fill.hpp>

#include <gtest/gtest.h>

#include <array>

#include "../../looped_commands.hpp"
#include "language_mode.hpp"

namespace
{
    /// @brief Has 4 bytes, but not the alignment a set needs.
    struct Colour
    {
            unsigned char red, green, blue, alpha;
    };
} // namespace

TEST(Small_FillKernel, SY_IN_MODE(WritesAValueNoSetCanWrite))
{
    LoopedCommands commands;
    std::array<double, 3> numbers{};
    ASSERT_EQ(SushiSYCL::fill(commands, numbers.data(), 2.5, 2), SushiSYCL::Status::Ok);
    EXPECT_EQ(numbers, (std::array<double, 3>{2.5, 2.5, 0.0}));
    EXPECT_EQ(commands.launches, 1);
}

TEST(Small_FillKernel, SY_IN_MODE(LeavesAValueWithoutItsAlignmentToAKernel))
{
    LoopedCommands commands;
    std::array<Colour, 2> colours{};
    ASSERT_EQ(SushiSYCL::fill(commands, colours.data(), Colour{1, 2, 3, 4}, 2),
              SushiSYCL::Status::Ok);
    EXPECT_EQ(colours[1].alpha, 4);
    EXPECT_EQ(commands.sets, 0);
}

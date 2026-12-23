/**************************************************************************/
/* test_elements.cpp                                                      */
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
 * @file test_elements.cpp
 * @brief Tests fills a backend's own set command can do, in a source without kernels.
 * @author Mustafa Garip
 * @see tests/direct/memory_commands/README.md
 */

#include <SushiSYCL/memory_commands/fill.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "../../looped_commands.hpp"

using SushiSYCL::Status;

TEST(Small_Fill, WritesValuesOfOneTwoAndFourBytesAsSets)
{
    LoopedCommands commands;
    std::array<unsigned char, 3> bytes{};
    std::array<std::int16_t, 3> halves{};
    std::array<float, 3> floats{};
    ASSERT_EQ(SushiSYCL::fill(commands, bytes.data(), static_cast<unsigned char>(200), 3),
              Status::Ok);
    ASSERT_EQ(SushiSYCL::fill(commands, halves.data(), static_cast<std::int16_t>(-2), 3),
              Status::Ok);
    ASSERT_EQ(SushiSYCL::fill(commands, floats.data(), 1.5F, 2), Status::Ok);
    EXPECT_EQ(bytes, (std::array<unsigned char, 3>{200, 200, 200}));
    EXPECT_EQ(halves, (std::array<std::int16_t, 3>{-2, -2, -2}));
    EXPECT_EQ(floats, (std::array<float, 3>{1.5F, 1.5F, 0.0F}));
    EXPECT_EQ(commands.sets, 3);
    EXPECT_EQ(commands.launches, 0);
}

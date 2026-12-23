/**************************************************************************/
/* test_launch.cpp                                                        */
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
 * @file test_launch.cpp
 * @brief Tests how a kernel is launched through a receiver of commands.
 * @author Mustafa Garip
 * @see tests/direct/launch/README.md
 */

#include <SushiSYCL/launch/launch.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

#include <SushiSYCL/launch_shapes/range64.hpp>

#include "../looped_commands.hpp"
#include "language_mode.hpp"

using SushiSYCL::Index64;
using SushiSYCL::Range64;
using SushiSYCL::Status;

/// @brief Names a kernel.
class NamedLaunch;

namespace
{
    /// @brief Takes the same commands as `LoopedCommands` and is another type.
    struct OtherCommands : LoopedCommands
    {
    };
} // namespace

TEST(Small_Launch, SY_IN_MODE(RunsTheKernelOncePerItem))
{
    LoopedCommands commands;
    std::vector<int> runs(2 * 3 * 4, 0);
    int* const run = runs.data();
    const Status status = SushiSYCL::launch(commands, Range64(2, 3, 4),
                                            [run](Index64<3> index)
                                            {
                                                ++run[(index[0] * 3 + index[1]) * 4 + index[2]];
                                            });
    EXPECT_EQ(status, Status::Ok);
    EXPECT_EQ(commands.launches, 1);
    EXPECT_EQ(runs, std::vector<int>(2 * 3 * 4, 1));
}

TEST(Small_Launch, SY_IN_MODE(NamesTheKernelAsTheProgramAsks))
{
    LoopedCommands commands;
    ASSERT_EQ(SushiSYCL::launch<NamedLaunch>(commands, Range64(1),
                                             [](Index64<1>)
                                             {
                                             }),
              Status::Ok);
    EXPECT_EQ(std::string_view(commands.last.kernel->name), "_ZTS11NamedLaunch");
}

TEST(Small_Launch, SY_IN_MODE(GivesTwoKernelsWithoutANameDifferentSymbols))
{
    LoopedCommands commands;
    ASSERT_EQ(SushiSYCL::launch(commands, Range64(1),
                                [](Index64<1>)
                                {
                                }),
              Status::Ok);
    const std::string_view first = commands.last.kernel->name;
    ASSERT_EQ(SushiSYCL::launch(commands, Range64(1),
                                [](Index64<1>)
                                {
                                }),
              Status::Ok);
    EXPECT_NE(first, commands.last.kernel->name);
}

TEST(Small_Launch, SY_IN_MODE(LaunchesOneKernelThroughReceiversOfTwoTypes))
{
    LoopedCommands commands;
    OtherCommands others;
    int runs = 0;
    const auto kernel = [count = &runs](Index64<1>)
    {
        ++*count;
    };
    ASSERT_EQ(SushiSYCL::launch(commands, Range64(3), kernel), Status::Ok);
    ASSERT_EQ(SushiSYCL::launch(others, Range64(4), kernel), Status::Ok);
    EXPECT_EQ(runs, 7);
}

TEST(Small_Launch, SY_IN_MODE(GivesNoCommandForAnEmptyShape))
{
    LoopedCommands commands;
    EXPECT_EQ(SushiSYCL::launch(commands, Range64(4, 0),
                                [](Index64<2>)
                                {
                                }),
              Status::Ok);
    EXPECT_EQ(commands.launches, 0);
}

TEST(Small_Launch, SY_IN_MODE(ReturnsWhatTheReceiverAnswered))
{
    LoopedCommands commands;
    commands.answer = Status::OutOfHostMemory;
    EXPECT_EQ(SushiSYCL::launch(commands, Range64(1),
                                [](Index64<1>)
                                {
                                }),
              Status::OutOfHostMemory);
}

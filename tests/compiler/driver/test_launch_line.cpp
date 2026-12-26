/**************************************************************************/
/* test_launch_line.cpp                                                   */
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
 * @file test_launch_line.cpp
 * @brief Tests that the driver's own options are told from the compile line behind them.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/launch_line.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

using SushiSYCL::Compiler::LaunchLine;
using SushiSYCL::Compiler::parse_launch_line;

using Words = std::vector<std::string>;

TEST(Small_LaunchLine, SplitsTheLineOfACompilerLauncher)
{
    const LaunchLine line = parse_launch_line(
        {"--front-end", "/f/clang++", "--passthrough-launcher", "ccache", "--passthrough-launcher",
         "-v", "--launch", "/c/clang++", "-c", "a.cpp"});

    EXPECT_EQ(line.front_end, "/f/clang++");
    EXPECT_EQ(line.passthrough_launcher, (Words{"ccache", "-v"}));
    EXPECT_EQ(line.compiler, "/c/clang++");
    EXPECT_EQ(line.arguments, (Words{"-c", "a.cpp"}));
    EXPECT_EQ(line.problem, "");
}

TEST(Small_LaunchLine, ReadsALineTypedByHandAsArgumentsOnly)
{
    const LaunchLine line = parse_launch_line({"a.cpp", "--front-end", "b"});

    EXPECT_EQ(line.compiler, "");
    EXPECT_EQ(line.front_end, "");
    EXPECT_EQ(line.arguments, (Words{"a.cpp", "--front-end", "b"}));
}

TEST(Small_LaunchLine, LeavesWhatFollowsTheCompilerAlone)
{
    const LaunchLine line = parse_launch_line({"--launch", "clang++", "--launch", "x"});

    EXPECT_EQ(line.compiler, "clang++");
    EXPECT_EQ(line.arguments, (Words{"--launch", "x"}));
}

TEST(Small_LaunchLine, SplitsTheListOfTargetsToExpand)
{
    const LaunchLine line = parse_launch_line({"--expand-targets", "this-machine,,host"});

    EXPECT_EQ(line.expanded_targets, (Words{"this-machine", "host"}));
    EXPECT_EQ(line.problem, "");
}

/// @brief Runs one line whose last option lacks its value per row.
class Small_LaunchLineRefusal : public testing::TestWithParam<Words>
{
};

TEST_P(Small_LaunchLineRefusal, NamesTheOptionWithoutAValue)
{
    EXPECT_NE(parse_launch_line(GetParam()).problem.find("--"), std::string::npos);
}

INSTANTIATE_TEST_SUITE_P(Small_Options, Small_LaunchLineRefusal,
                         testing::Values(Words{"--front-end"}, Words{"--launch"},
                                         Words{"--passthrough-launcher"}, Words{"--launch", ""},
                                         Words{"--expand-targets"},
                                         Words{"--expand-targets", ","}));

/**************************************************************************/
/* test_run_options.cpp                                                   */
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
 * @file test_run_options.cpp
 * @brief Tests which command lines the launch benchmark takes and what it says about the others.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/launch/README.md
 */

#include "run_options.hpp"

#include <gtest/gtest.h>

using LaunchBenchmark::parse_options;
using LaunchBenchmark::ParsedOptions;

TEST(Small_LaunchRunOptions, AnEmptyCommandLineKeepsTheDefaults)
{
    const ParsedOptions parsed = parse_options({});

    EXPECT_EQ(parsed.error, "");
    EXPECT_EQ(parsed.options.samples, 100U);
    EXPECT_EQ(parsed.options.warm_ups, 10U);
    EXPECT_EQ(parsed.options.launches, 200U);
    EXPECT_EQ(parsed.options.group_size, 64U);
}

TEST(Small_LaunchRunOptions, EachOptionSetsItsOwnNumber)
{
    const ParsedOptions parsed = parse_options(
        {"--group-size", "4", "--samples", "1", "--launches", "2", "--warm-ups", "0"});

    EXPECT_EQ(parsed.error, "");
    EXPECT_EQ(parsed.options.samples, 1U);
    EXPECT_EQ(parsed.options.warm_ups, 0U);
    EXPECT_EQ(parsed.options.launches, 2U);
    EXPECT_EQ(parsed.options.group_size, 4U);
}

TEST(Small_LaunchRunOptions, AnUnknownOptionIsNamedWithTheKnownOnes)
{
    EXPECT_EQ(parse_options({"--sample", "3"}).error,
              "unknown option --sample; there is --samples, --warm-ups, --launches, --group-size");
}

TEST(Small_LaunchRunOptions, AnOptionWithoutAWholeNumberIsRefused)
{
    EXPECT_EQ(parse_options({"--samples"}).error, "--samples takes a number from 1 on");
    EXPECT_EQ(parse_options({"--samples", "3x"}).error, "--samples takes a number from 1 on");
    EXPECT_EQ(parse_options({"--samples", "-3"}).error, "--samples takes a number from 1 on");
    EXPECT_EQ(parse_options({"--launches", "0"}).error, "--launches takes a number from 1 on");
    EXPECT_EQ(parse_options({"--warm-ups", ""}).error, "--warm-ups takes a number from 0 on");
}

/**************************************************************************/
/* test_sycl_options.cpp                                                  */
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
 * @file test_sycl_options.cpp
 * @brief Tests that the SYCL options are taken out of a compile line and nothing else is.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/sycl_options.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

using SushiSYCL::Compiler::parse_sycl_options;
using SushiSYCL::Compiler::SyclOptions;

using Names = std::vector<std::string>;

TEST(Small_SyclOptions, TakesTheSyclOptionsAndKeepsTheRestInOrder)
{
    const SyclOptions options =
        parse_sycl_options({"-O2", "-fsycl", "-fsycl-targets=gpu,host", "-c", "a.cpp"});

    EXPECT_TRUE(options.enabled);
    EXPECT_EQ(options.targets, (Names{"gpu", "host"}));
    EXPECT_EQ(options.other_arguments, (Names{"-O2", "-c", "a.cpp"}));
    EXPECT_EQ(options.unknown_option, "");
}

TEST(Small_SyclOptions, LetsTheLastOfTwoOptionsDecide)
{
    EXPECT_FALSE(parse_sycl_options({"-fsycl", "-fno-sycl"}).enabled);
    EXPECT_TRUE(parse_sycl_options({"-fno-sycl", "-fsycl"}).enabled);
    EXPECT_EQ(parse_sycl_options({"-fsycl-targets=a", "-fsycl-targets=b"}).targets, Names{"b"});
}

TEST(Small_SyclOptions, WantsLineTablesOnADeviceOnlyByName)
{
    EXPECT_FALSE(parse_sycl_options({"-fsycl", "-g"}).has_device_line_tables);

    const SyclOptions options = parse_sycl_options({"-fsycl", "-fsycl-device-line-tables"});
    EXPECT_TRUE(options.has_device_line_tables);
    EXPECT_EQ(options.other_arguments, Names{});
    EXPECT_EQ(options.unknown_option, "");
}

TEST(Small_SyclOptions, SkipsEmptyNamesInTheTargetList)
{
    EXPECT_EQ(parse_sycl_options({"-fsycl-targets="}).targets, Names{});
    EXPECT_EQ(parse_sycl_options({"-fsycl-targets=,a,,b,"}).targets, (Names{"a", "b"}));
}

TEST(Small_SyclOptions, LeavesTheValueOfAForwardingOptionAlone)
{
    const Names line{"-Xclang", "-fsycl-is-host", "-Xlinker", "-fsycl", "-mllvm"};

    const SyclOptions options = parse_sycl_options(line);

    EXPECT_FALSE(options.enabled);
    EXPECT_EQ(options.other_arguments, line);
    EXPECT_EQ(options.unknown_option, "");
}

TEST(Small_SyclOptions, ReadsNoOptionBehindTwoDashes)
{
    const SyclOptions options = parse_sycl_options({"-c", "--", "-fsycl"});

    EXPECT_FALSE(options.enabled);
    EXPECT_EQ(options.other_arguments, (Names{"-c", "--", "-fsycl"}));
}

TEST(Small_SyclOptions, NamesTheFirstOptionItDoesNotKnow)
{
    const SyclOptions options =
        parse_sycl_options({"-fsycl", "-fno-sycl-rdc", "-fsycl-device-only"});

    EXPECT_EQ(options.unknown_option, "-fno-sycl-rdc");
}

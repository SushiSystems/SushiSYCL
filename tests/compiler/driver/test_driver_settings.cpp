/**************************************************************************/
/* test_driver_settings.cpp                                               */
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
 * @file test_driver_settings.cpp
 * @brief Tests how `sushisycl.toml` is read and which value comes first.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/driver_settings.hpp>

#include <gtest/gtest.h>

#include <string>
#include <string_view>

using SushiSYCL::Compiler::DriverSettings;
using SushiSYCL::Compiler::read_driver_settings;
using SushiSYCL::Compiler::ReadSettings;
using SushiSYCL::Compiler::with_variables;

TEST(Small_DriverSettings, ReadsEverySetting)
{
    const ReadSettings read = read_driver_settings("# Written at install.\r\n"
                                                   "format_version = 1\r\n"
                                                   "\r\n"
                                                   "front_end = 'C:\\llvm bin\\clang++.exe'\r\n"
                                                   "nvidia_tools = '/opt/nvidia'\n"
                                                   "amd_tools = '/opt/rocm/lib/llvm'\n"
                                                   "plugins = '../lib'");

    EXPECT_EQ(read.problem, "");
    EXPECT_EQ(read.settings.front_end, "C:\\llvm bin\\clang++.exe");
    EXPECT_EQ(read.settings.nvidia_tools, "/opt/nvidia");
    EXPECT_EQ(read.settings.amd_tools, "/opt/rocm/lib/llvm");
    EXPECT_EQ(read.settings.plugins, "../lib");
}

TEST(Small_DriverSettings, LetsAVariableReplaceASetting)
{
    const DriverSettings settings =
        with_variables({"file-clang++", "file-nvidia", "", ""},
                       [](std::string_view name)
                       {
                           return std::string(name == "SY_NVIDIA_TOOLS" ? "variable-nvidia" : "");
                       });

    EXPECT_EQ(settings.front_end, "file-clang++");
    EXPECT_EQ(settings.nvidia_tools, "variable-nvidia");
}

/// @brief Holds a file the reader refuses and a word its message has to hold.
struct RefusedFile
{
        std::string_view label; /**< Names the row in the test's name. */
        std::string_view text;  /**< The text of the file. */
        std::string_view named; /**< What the message names. */
};

/// @brief Reads one refused file per row.
class Small_DriverSettingsRefusal : public testing::TestWithParam<RefusedFile>
{
};

TEST_P(Small_DriverSettingsRefusal, NamesTheLine)
{
    const ReadSettings read = read_driver_settings(GetParam().text);

    EXPECT_NE(read.problem.find(GetParam().named), std::string::npos) << read.problem;
}

INSTANTIATE_TEST_SUITE_P(
    Small_Files, Small_DriverSettingsRefusal,
    testing::Values(
        RefusedFile{"NewerVersion", "format_version = 2\n", "version 2 is not 1"},
        RefusedFile{"NoVersion", "front_end = 'clang++'\n", "no format_version"},
        RefusedFile{"UnknownKey", "format_version = 1\ntools = 'x'\n", "line 2: unknown"},
        RefusedFile{"DoubleQuotes", "format_version = 1\nfront_end = \"x\"\n", "line 2: a path"}),
    [](const testing::TestParamInfo<RefusedFile>& row)
    {
        return std::string(row.param.label);
    });

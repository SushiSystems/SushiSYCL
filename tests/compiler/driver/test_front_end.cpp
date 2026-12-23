/**************************************************************************/
/* test_front_end.cpp                                                     */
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
 * @file test_front_end.cpp
 * @brief Tests the command lines of the clang++ that compiles SYCL sources.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/front_end.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

using SushiSYCL::Compiler::Command;
using SushiSYCL::Compiler::FrontEnd;

TEST(Small_FrontEnd, KeepsTheUsersArgumentsLastAndInOrder)
{
    const std::vector<std::string> arguments{"-O2", "-c", "a.cpp", "-o", "a.o"};

    const Command command = FrontEnd("clang++").host_pass(arguments, {"FIRST", "SECOND"});

    EXPECT_EQ(command.program, "clang++");
    ASSERT_GE(command.arguments.size(), arguments.size());
    EXPECT_TRUE(std::equal(arguments.rbegin(), arguments.rend(), command.arguments.rbegin()));
    EXPECT_EQ(std::ranges::count(command.arguments, "-DFIRST"), 1);
    EXPECT_EQ(std::ranges::count(command.arguments, "-DSECOND"), 1);
    EXPECT_TRUE(command.reads_response_files);
}

TEST(Small_FrontEnd, KnowsTheCompilersOfMsvcsFormByTheirName)
{
    EXPECT_TRUE(FrontEnd("cl").takes_msvc_options());
    EXPECT_TRUE(FrontEnd("C:\\VC\\bin\\cl.exe").takes_msvc_options());
    EXPECT_TRUE(FrontEnd("C:/llvm/bin/clang-cl.exe").takes_msvc_options());
    EXPECT_FALSE(FrontEnd("C:/clang-cl/bin/clang++.exe").takes_msvc_options());
    EXPECT_FALSE(FrontEnd("/usr/bin/clang++").takes_msvc_options());
}

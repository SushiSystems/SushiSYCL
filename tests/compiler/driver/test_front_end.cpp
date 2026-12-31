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

#include <SushiSYCL/driver/host_job.hpp>

#include "../scripted_runner.hpp"

using SushiSYCL::Compiler::Command;
using SushiSYCL::Compiler::DevicePassOptions;
using SushiSYCL::Compiler::FrontEnd;
using SushiSYCL::Compiler::HostJob;

TEST(Small_FrontEnd, KeepsTheUsersArgumentsLastAndInOrder)
{
    const std::vector<std::string> arguments{"-O2", "-c", "a.cpp", "-o", "a.o"};

    const Command command =
        FrontEnd("clang++").host_pass(arguments, {{"FIRST", "SECOND"}, {}, false});

    EXPECT_EQ(command.program, "clang++");
    ASSERT_GE(command.arguments.size(), arguments.size());
    EXPECT_TRUE(std::equal(arguments.rbegin(), arguments.rend(), command.arguments.rbegin()));
    EXPECT_EQ(std::ranges::count(command.arguments, "-DFIRST"), 1);
    EXPECT_EQ(std::ranges::count(command.arguments, "-DSECOND"), 1);
    EXPECT_TRUE(command.reads_response_files);
}

TEST(Small_FrontEnd, IncludesTheIntegrationHeaderBeforeTheUsersArguments)
{
    const Command command =
        FrontEnd("clang++").host_pass({"-include", "own.hpp", "a.cpp"}, {{}, "first.hpp", true});

    EXPECT_EQ(value_after(command, "-include"), "first.hpp");
    EXPECT_TRUE(has_argument(command, "-Werror=ignored-attributes"));
}

TEST(Small_FrontEnd, RunsTheHostsJobWithAnotherOutput)
{
    const Command command = FrontEnd("clang++").host_job(
        {"-triple", "x86", "-emit-obj", "-o", "a.o", "-x", "c++", "a.cpp"}, "folder/host.o",
        {{"FIRST"}, "first.hpp", true});

    EXPECT_EQ(command.arguments,
              (std::vector<std::string>{"-cc1", "-fsycl-is-host", "-DFIRST",
                                        "-Werror=ignored-attributes",
                                        "-fpch-instantiate-templates", "-include", "first.hpp",
                                        "-triple", "x86", "-emit-obj", "-o", "folder/host.o", "-x",
                                        "c++", "a.cpp"}));
    EXPECT_TRUE(command.reads_response_files);
}

TEST(Small_FrontEnd, AsksForTheJobsOfAPlainCompile)
{
    const Command command = FrontEnd("clang++").job_query({"-save-temps", "-c", "a.cpp"});

    EXPECT_EQ(command.arguments, (std::vector<std::string>{"-###", "-c", "a.cpp"}));
}

TEST(Small_FrontEnd, CompilesTheSourceOfAJobForADevice)
{
    HostJob job;
    job.triple = "x86";
    job.cpu = "x86-64";
    job.language_arguments = {"-std=c++17"};
    job.input_kind = "c++";
    job.input = "a.cpp";
    DevicePassOptions options;
    options.target_arguments = {"-triple", "nvptx64"};
    options.output_action = "-S";
    options.arithmetic = {"fast", "-fwrapv"};
    options.output = "a.ptx";

    EXPECT_EQ(FrontEnd("clang++").device_pass(job, options).arguments,
              (std::vector<std::string>{"-cc1", "-fsycl-is-device", "-aux-triple", "x86",
                                        "-aux-target-cpu", "x86-64", "-triple", "nvptx64",
                                        "-ffp-contract=fast", "-fwrapv", "-fmath-errno",
                                        "-fno-builtin-lround", "-fno-builtin-lroundf", "-std=c++17",
                                        "-S", "-o", "a.ptx", "-x", "c++", "a.cpp"}));
}

TEST(Small_FrontEnd, LetsADevicePassFindItsOwnHeadersBeforeThoseOfTheSystem)
{
    HostJob job;
    job.language_arguments = {"-internal-isystem", "/usr/include"};

    const std::vector<std::string> line =
        FrontEnd("clang++", "/sy/headers").device_pass(job, {}).arguments;

    const std::vector<std::string> expected{"-internal-isystem", "/sy/headers", "-internal-isystem",
                                            "/usr/include"};
    EXPECT_NE(std::ranges::search(line, expected).begin(), line.end());
}

TEST(Small_FrontEnd, KnowsTheCompilersOfMsvcsFormByTheirName)
{
    EXPECT_TRUE(FrontEnd("cl").takes_msvc_options());
    EXPECT_TRUE(FrontEnd("C:\\VC\\bin\\cl.exe").takes_msvc_options());
    EXPECT_TRUE(FrontEnd("C:/llvm/bin/clang-cl.exe").takes_msvc_options());
    EXPECT_FALSE(FrontEnd("C:/clang-cl/bin/clang++.exe").takes_msvc_options());
    EXPECT_FALSE(FrontEnd("/usr/bin/clang++").takes_msvc_options());
}

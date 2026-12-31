/**************************************************************************/
/* test_host_job.cpp                                                      */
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
 * @file test_host_job.cpp
 * @brief Tests what a device pass takes over from the host's job and what stays with the host.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/host_job.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

using SushiSYCL::Compiler::HostJob;
using SushiSYCL::Compiler::JobAction;
using SushiSYCL::Compiler::parse_host_job;

using Words = std::vector<std::string>;

TEST(Small_HostJob, KeepsHowTheSourceIsParsed)
{
    const HostJob job =
        parse_host_job({"-D", "NAME=1", "-I", "modules", "-internal-isystem", "C:/std",
                        "-std=c++17", "-fms-extensions", "-fdelayed-template-parsing", "-Wall",
                        "-ferror-limit", "19", "-x", "c++", "a.cpp"});

    EXPECT_EQ(
        job.language_arguments,
        (Words{"-D", "NAME=1", "-I", "modules", "-internal-isystem", "C:/std", "-std=c++17",
               "-fms-extensions", "-fdelayed-template-parsing", "-Wall", "-ferror-limit", "19"}));
    EXPECT_EQ(job.input_kind, "c++");
    EXPECT_EQ(job.input, "a.cpp");
}

TEST(Small_HostJob, LeavesTheHostsCodeGenerationOut)
{
    const HostJob job = parse_host_job({"-O0",
                                        "-fmath-errno",
                                        "-fms-volatile",
                                        "-mrelocation-model",
                                        "pic",
                                        "-pic-level",
                                        "2",
                                        "-mframe-pointer=none",
                                        "-funwind-tables=2",
                                        "-tune-cpu",
                                        "generic",
                                        "-gcodeview",
                                        "-gno-column-info",
                                        "-mllvm",
                                        "-some-pass",
                                        "-vectorize-loops",
                                        "-faddrsig",
                                        "--dependent-lib=msvcrt",
                                        "-fsanitize=address",
                                        "a.cpp"});

    EXPECT_EQ(job.language_arguments, Words{});
}

TEST(Small_HostJob, ReadsWhatThePassesNeedToKnow)
{
    const HostJob job = parse_host_job(
        {"-triple", "x86_64-pc-windows-msvc", "-emit-obj", "-target-cpu", "x86-64",
         "-target-feature", "+avx2", "-ffp-contract=on", "-fwrapv", "-debug-info-kind=constructor",
         "-include-pch", "a.pch", "-dependency-file", "a.d", "-o", "a.o", "-x", "c++", "a.cpp"});

    EXPECT_EQ(job.action, JobAction::Compile);
    EXPECT_EQ(job.triple, "x86_64-pc-windows-msvc");
    EXPECT_EQ(job.cpu, "x86-64");
    EXPECT_EQ(job.cpu_features, Words{"+avx2"});
    EXPECT_EQ(job.contraction, "on");
    EXPECT_TRUE(job.wraps_integers);
    EXPECT_TRUE(job.writes_object);
    EXPECT_EQ(job.language_arguments, Words{});
    EXPECT_EQ(job.precompiled_header, "a.pch");
    EXPECT_EQ(job.dependency_file, "a.d");
    EXPECT_EQ(job.output, "a.o");
}

TEST(Small_HostJob, TellsWhatTheJobMakes)
{
    EXPECT_FALSE(parse_host_job({"-S", "a.cpp"}).writes_object);
    EXPECT_FALSE(parse_host_job({"-emit-llvm-bc", "a.cpp"}).writes_object);
    EXPECT_EQ(parse_host_job({"-S", "a.cpp"}).action, JobAction::Compile);
    EXPECT_EQ(parse_host_job({"-fsyntax-only", "a.cpp"}).action, JobAction::CheckSyntax);
    EXPECT_EQ(parse_host_job({"-emit-pch", "a.hpp"}).action, JobAction::PrecompileHeader);
    EXPECT_EQ(parse_host_job({"-E", "a.cpp"}).action, JobAction::Preprocess);
}

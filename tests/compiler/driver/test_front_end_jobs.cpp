/**************************************************************************/
/* test_front_end_jobs.cpp                                                */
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
 * @file test_front_end_jobs.cpp
 * @brief Tests which jobs are read from what `clang++ -###` prints.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/front_end_jobs.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

using SushiSYCL::Compiler::front_end_jobs;

using Jobs = std::vector<std::vector<std::string>>;

TEST(Small_FrontEndJobs, ReturnsTheArgumentsOfEachCompileJobAndNoOther)
{
    // The form of clang 23's output on Windows, cut to a few arguments.
    const std::string printed = "clang version 23.0.0git\n"
                                "InstalledDir: C:\\llvm\\bin\n"
                                " \"C:\\\\llvm\\\\bin\\\\clang++.exe\" \"-cc1\" \"-triple\" \"x86\" "
                                "\"-x\" \"c++\" \"a.cpp\"\n"
                                " \"C:\\\\llvm\\\\bin\\\\clang++.exe\" \"-cc1\" \"b.cpp\"\n"
                                " \"C:\\\\llvm\\\\bin\\\\lld-link.exe\" \"-out:a.exe\"\n";

    EXPECT_EQ(front_end_jobs(printed),
              (Jobs{{"-triple", "x86", "-x", "c++", "a.cpp"}, {"b.cpp"}}));
}

TEST(Small_FrontEndJobs, UndoesTheEscapesOfAnArgument)
{
    const std::string printed = R"( "clang++" "-cc1" "-DTEXT=\"a b\"" "C:\\one two\\a.cpp" "\$x")";

    EXPECT_EQ(front_end_jobs(printed), (Jobs{{R"(-DTEXT="a b")", R"(C:\one two\a.cpp)", "$x"}}));
}

TEST(Small_FrontEndJobs, FindsNoJobInAMessage)
{
    EXPECT_EQ(front_end_jobs("clang++: error: no such file: 'a.cpp'\n"), Jobs{});
}

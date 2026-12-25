/**************************************************************************/
/* test_compile_case.cpp                                                  */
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
 * @file test_compile_case.cpp
 * @brief Tests how the compile of a source is taken from a build tree.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/compile_time/README.md
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "compile_case.hpp"

namespace CompileTimeBenchmark::Testing
{
    namespace
    {
        using Words = std::vector<std::string>;

        /// @brief Returns a tree whose launcher starts the lines with `-fsycl`.
        Tree launched_tree()
        {
            return {"sushisycl", "/tree", "\"/my tools/sushisycl++\" --launch"};
        }

        /// @brief Returns the entries of a tree with one plain source and one with a kernel.
        std::vector<CompileEntry> entries()
        {
            return {{"/tree", "clang++ -O1 -o old/plain.o -c /source/core/plain.cpp",
                     "/source/core/plain.cpp"},
                    {"/tree", "clang++ -fsycl -o old/kernel.o -c /source/core/kernel.cpp",
                     "/source/core/kernel.cpp"},
                    {"/tree", "clang++ -o old/kernel.o -c /source/tests/kernel.cpp",
                     "/source/tests/kernel.cpp"}};
        }
    } // namespace

    /// @brief Tests that the object goes to the run's file and the rest of the line stays.
    TEST(Small_CompileCase, TheObjectLeavesTheTree)
    {
        const FoundCase found = find_case(launched_tree(), entries(), "plain.cpp", "/run/x.o");

        EXPECT_EQ(found.problem, "");
        EXPECT_EQ(found.compile.source, "plain.cpp");
        EXPECT_EQ(found.compile.tree, "sushisycl");
        EXPECT_EQ(found.compile.directory, "/tree");
        EXPECT_EQ(found.compile.command.program, "clang++");
        EXPECT_EQ(found.compile.command.arguments,
                  (Words{"-O1", "-o", "/run/x.o", "-c", "/source/core/plain.cpp"}));
    }

    /// @brief Tests that the launcher starts a line with `-fsycl`, as the build does.
    TEST(Small_CompileCase, TheLauncherStartsALineWithKernels)
    {
        const FoundCase found =
            find_case(launched_tree(), entries(), "core\\kernel.cpp", "/run/x.o");

        EXPECT_EQ(found.problem, "");
        EXPECT_EQ(found.compile.command.program, "/my tools/sushisycl++");
        EXPECT_EQ(found.compile.command.arguments,
                  (Words{"--launch", "clang++", "-fsycl", "-o", "/run/x.o", "-c",
                         "/source/core/kernel.cpp"}));
    }

    /// @brief Tests that a source the tree lacks, or holds twice, is refused by its name.
    TEST(Small_CompileCase, ASourceThatIsNotOneIsRefused)
    {
        EXPECT_EQ(find_case(launched_tree(), entries(), "lain.cpp", "x.o").problem,
                  "sushisycl compiles no lain.cpp");
        EXPECT_NE(find_case(launched_tree(), entries(), "kernel.cpp", "x.o")
                      .problem.find("more than one kernel.cpp"),
                  std::string::npos);
    }

    /// @brief Tests that a line without an object is refused.
    TEST(Small_CompileCase, ALineWithoutAnObjectIsRefused)
    {
        const std::vector<CompileEntry> bare{{"/tree", "clang++ -c a.cpp", "a.cpp"}};

        EXPECT_NE(find_case(launched_tree(), bare, "a.cpp", "x.o").problem, "");
    }
} // namespace CompileTimeBenchmark::Testing

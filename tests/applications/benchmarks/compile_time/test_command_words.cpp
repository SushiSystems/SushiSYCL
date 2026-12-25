/**************************************************************************/
/* test_command_words.cpp                                                 */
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
 * @file test_command_words.cpp
 * @brief Tests how a command line is split into its words.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/compile_time/README.md
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "command_words.hpp"

namespace CompileTimeBenchmark::Testing
{
    using Words = std::vector<std::string>;

    /// @brief Tests that any run of blanks parts two words.
    TEST(Small_CommandWords, BlanksPartTheWords)
    {
        EXPECT_EQ(split_command_line("  clang++  -c\ta.cpp "), (Words{"clang++", "-c", "a.cpp"}));
        EXPECT_EQ(split_command_line(""), Words{});
    }

    /// @brief Tests that a quoted part keeps its blanks and joins the word it stands in.
    TEST(Small_CommandWords, AQuotedPartKeepsItsBlanks)
    {
        EXPECT_EQ(split_command_line(R"("C:/Program Files/clang++" --path="a b" "")"),
                  (Words{"C:/Program Files/clang++", "--path=a b", ""}));
    }

    /// @brief Tests that an escaped quote is part of the word, as in the value of a macro.
    TEST(Small_CommandWords, AnEscapedQuoteIsPartOfTheWord)
    {
        EXPECT_EQ(split_command_line(R"(-DNAME=\"a\" "-DTEXT=\"b c\"")"),
                  (Words{R"(-DNAME="a")", R"(-DTEXT="b c")"}));
    }

#if defined(_WIN32)
    /// @brief Tests that a backslash of a path stays, and that two before a quote are one.
    TEST(Small_CommandWords, ABackslashOfAPathStays)
    {
        EXPECT_EQ(split_command_line(R"(D:\llvm\clang++.exe "D:\a b\\" next)"),
                  (Words{R"(D:\llvm\clang++.exe)", R"(D:\a b\)", "next"}));
    }
#endif
} // namespace CompileTimeBenchmark::Testing

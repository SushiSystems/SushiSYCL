/**************************************************************************/
/* test_response_file.cpp                                                 */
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
 * @file test_response_file.cpp
 * @brief Tests that response files are read as clang++ reads them and written so that it reads them back.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/response_file.hpp>

#include <gtest/gtest.h>

#include <map>
#include <optional>
#include <string>
#include <vector>

using SushiSYCL::Compiler::expand_response_files;
using SushiSYCL::Compiler::ExpandedArguments;
using SushiSYCL::Compiler::FileReader;
using SushiSYCL::Compiler::response_file_text;

using Arguments = std::vector<std::string>;

/// @brief Returns a reader of the files @p files holds by name.
static FileReader files_in_memory(const std::map<std::string, std::string>& files)
{
    return [files](const std::string& path) -> std::optional<std::string>
    {
        const auto file = files.find(path);
        return file == files.end() ? std::nullopt : std::optional<std::string>(file->second);
    };
}

TEST(Small_ResponseFile, PutsTheArgumentsOfAFileInItsPlace)
{
    const ExpandedArguments expanded = expand_response_files(
        {"-O2", "@flags.rsp", "a.cpp"}, files_in_memory({{"flags.rsp", " -g\r\n\t-fsycl \n"}}));

    EXPECT_EQ(expanded.arguments, (Arguments{"-O2", "-g", "-fsycl", "a.cpp"}));
    EXPECT_EQ(expanded.problem, "");
}

TEST(Small_ResponseFile, ReadsAFileAFileNames)
{
    const FileReader reader = files_in_memory({{"a", "1 @b 3"}, {"b", "2"}});

    EXPECT_EQ(expand_response_files({"@a", "@b"}, reader).arguments,
              (Arguments{"1", "2", "3", "2"}));
}

TEST(Small_ResponseFile, KeepsTheNameOfAFileItCannotRead)
{
    EXPECT_EQ(expand_response_files({"@missing"}, files_in_memory({})).arguments,
              Arguments{"@missing"});
}

TEST(Small_ResponseFile, SkipsAByteOrderMark)
{
    EXPECT_EQ(expand_response_files({"@a"}, files_in_memory({{"a", "\xEF\xBB\xBF-g"}})).arguments,
              Arguments{"-g"});
}

TEST(Small_ResponseFile, RefusesAFileThatIncludesItself)
{
    const FileReader reader = files_in_memory({{"a", "@b"}, {"b", "@a"}});

    EXPECT_NE(expand_response_files({"@a"}, reader).problem.find("'a' includes itself"),
              std::string::npos);
}

TEST(Small_ResponseFile, RefusesWindowsQuotingOnlyWhenAFileIsRead)
{
    const FileReader reader = files_in_memory({{"a", "-g"}});

    EXPECT_NE(expand_response_files({"--rsp-quoting=windows", "@a"}, reader).problem, "");
    EXPECT_EQ(expand_response_files({"--rsp-quoting=windows", "-g"}, reader).problem, "");
    EXPECT_EQ(expand_response_files({"--rsp-quoting=posix", "@a"}, reader).problem, "");
}

/// @brief Holds the text of a response file and the one argument clang++ reads from it.
struct QuotedArgument
{
        std::string text;     /**< What the file holds. */
        std::string argument; /**< What it means. */
};

/// @brief Reads one quoted argument per row.
class Small_ResponseFileQuoting : public testing::TestWithParam<QuotedArgument>
{
};

TEST_P(Small_ResponseFileQuoting, ReadsTheArgumentAsGnuToolsDo)
{
    const FileReader reader = files_in_memory({{"a", GetParam().text}});

    EXPECT_EQ(expand_response_files({"@a"}, reader).arguments, Arguments{GetParam().argument});
}

INSTANTIATE_TEST_SUITE_P(Small_Forms, Small_ResponseFileQuoting,
                         testing::Values(QuotedArgument{R"("-DP=a b")", "-DP=a b"},
                                         QuotedArgument{R"('-DP=a "b"')", R"(-DP=a "b")"},
                                         QuotedArgument{R"(-DP="a b"c)", "-DP=a bc"},
                                         QuotedArgument{R"(-DW=c:\\d)", R"(-DW=c:\d)"},
                                         QuotedArgument{R"(a\ b)", "a b"},
                                         QuotedArgument{R"("a\"b")", R"(a"b)"},
                                         QuotedArgument{R"(a\)", R"(a\)"}));

TEST(Small_ResponseFile, ReadsBackWhatItWrites)
{
    const Arguments arguments{
        "-DP=\"a b\"", R"(C:\folder\)", "it's", "two\nlines", "", "@name", "ş"};

    const std::string text = response_file_text(arguments);

    EXPECT_EQ(expand_response_files({"@a"}, files_in_memory({{"a", text}})).arguments, arguments);
}

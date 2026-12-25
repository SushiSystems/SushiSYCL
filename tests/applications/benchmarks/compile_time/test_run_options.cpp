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
 * @brief Tests the command line of the benchmark.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/compile_time/README.md
 */

#include <gtest/gtest.h>

#include "run_options.hpp"

namespace CompileTimeBenchmark::Testing
{
    namespace
    {
        /// @brief Returns the defaults the tests start from.
        RunOptions defaults()
        {
            return {{{"own", "/own", "/launch"}}, {"own.cpp"}, 3};
        }
    } // namespace

    /// @brief Tests that an empty line measures the defaults.
    TEST(Small_CompileTimeOptions, NoOptionKeepsTheDefaults)
    {
        const ParsedOptions parsed = parse_options({}, defaults());

        EXPECT_EQ(parsed.error, "");
        EXPECT_EQ(parsed.options.trees, defaults().trees);
        EXPECT_EQ(parsed.options.sources, defaults().sources);
        EXPECT_EQ(parsed.options.samples, 3u);
    }

    /// @brief Tests that given trees and sources stand in the place of the defaults.
    TEST(Small_CompileTimeOptions, GivenTreesAndSourcesReplaceTheDefaults)
    {
        const ParsedOptions parsed =
            parse_options({"--tree", "dpcpp=/a", "--tree", "sushisycl=/b", "--launcher",
                           "sushisycl=/bin/sushisycl++ --front-end=/clang++ --launch", "--source",
                           "x.cpp", "--source", "y.cpp", "--samples", "5", "--results", "out.txt"},
                          defaults());

        EXPECT_EQ(parsed.error, "");
        const std::vector<Tree> trees{
            {"dpcpp", "/a", ""},
            {"sushisycl", "/b", "/bin/sushisycl++ --front-end=/clang++ --launch"}};
        EXPECT_EQ(parsed.options.trees, trees);
        EXPECT_EQ(parsed.options.sources, (std::vector<std::string>{"x.cpp", "y.cpp"}));
        EXPECT_EQ(parsed.options.samples, 5u);
        EXPECT_EQ(parsed.options.results, "out.txt");
    }

    /// @brief Tests that a wrong value is refused with what the option takes.
    TEST(Small_CompileTimeOptions, AWrongValueIsRefusedByTheOptionsName)
    {
        EXPECT_NE(parse_options({"--tree", "/a"}, defaults()).error.find("--tree takes a name"),
                  std::string::npos);
        EXPECT_NE(parse_options({"--launcher", "other=/x"}, defaults()).error.find("--launcher"),
                  std::string::npos);
        EXPECT_NE(parse_options({"--samples", "0"}, defaults()).error.find("from 1 on"),
                  std::string::npos);
        EXPECT_NE(parse_options({"--source"}, defaults()).error.find("--source"),
                  std::string::npos);
        EXPECT_NE(parse_options({"--trees", "a=b"}, defaults()).error.find("unknown option"),
                  std::string::npos);
    }
} // namespace CompileTimeBenchmark::Testing

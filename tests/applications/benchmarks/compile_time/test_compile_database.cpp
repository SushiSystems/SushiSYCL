/**************************************************************************/
/* test_compile_database.cpp                                              */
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
 * @file test_compile_database.cpp
 * @brief Tests the reader of a compile database.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/compile_time/README.md
 */

#include <gtest/gtest.h>

#include "compile_database.hpp"

namespace CompileTimeBenchmark::Testing
{
    /// @brief Tests that the fields of every entry are read, in the order of the file.
    TEST(Small_CompileDatabase, EveryEntryIsRead)
    {
        const CompileDatabase database = read_compile_database(R"([
{
  "directory": "D:/tree",
  "command": "D:\\llvm\\clang++.exe -DA=\\\"1\\\" -c a.cpp",
  "file": "D:\\source\\a.cpp",
  "output": "D:/tree/a.obj"
},
{ "file": "b.cpp", "directory": "/tree", "command": "clang++ -c b.cpp" }
])");

        EXPECT_EQ(database.problem, "");
        ASSERT_EQ(database.entries.size(), 2u);
        EXPECT_EQ(database.entries[0].directory, "D:/tree");
        EXPECT_EQ(database.entries[0].command, R"(D:\llvm\clang++.exe -DA=\"1\" -c a.cpp)");
        EXPECT_EQ(database.entries[0].file, R"(D:\source\a.cpp)");
        EXPECT_EQ(database.entries[1].command, "clang++ -c b.cpp");
    }

    /// @brief Tests that a tree without a compile has an empty database.
    TEST(Small_CompileDatabase, AnEmptyArrayHasNoEntries)
    {
        const CompileDatabase database = read_compile_database("[]\n");

        EXPECT_EQ(database.problem, "");
        EXPECT_TRUE(database.entries.empty());
    }

    /// @brief Tests that a text the reader does not know is refused with the line it stopped in.
    TEST(Small_CompileDatabase, AnythingElseIsRefusedWithItsLine)
    {
        EXPECT_NE(read_compile_database("[\n{ \"file\": 1 }\n]").problem.find("line 2"),
                  std::string::npos);
        EXPECT_NE(read_compile_database("[{ \"file\": \"a.cpp\" }").problem, "");
        EXPECT_NE(read_compile_database("").problem, "");
        EXPECT_TRUE(read_compile_database("[{ \"file\": \"a.cpp\" }, 7]").entries.empty());
    }
} // namespace CompileTimeBenchmark::Testing

/**************************************************************************/
/* test_text_file.cpp                                                     */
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
 * @file test_text_file.cpp
 * @brief Tests that a text file is read whole, by a UTF-8 path.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/text_file.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

using SushiSYCL::Compiler::read_text_file;

TEST(Medium_TextFile, ReadsEveryByteOfAFileWithANameOutsideAscii)
{
    const std::string text("a\r\nb\0c\n", 7);
    const std::filesystem::path path =
        std::filesystem::path(testing::TempDir()) / u8"sushisycl_metin_ş漢.txt";
    std::ofstream(path, std::ios::binary) << text;
    const std::u8string name = path.u8string();

    const std::optional<std::string> read = read_text_file({name.begin(), name.end()});
    std::filesystem::remove(path);

    EXPECT_EQ(read, text);
}

TEST(Medium_TextFile, ReturnsNothingForAFileThatDoesNotExist)
{
    EXPECT_EQ(read_text_file(testing::TempDir() + "sushisycl_no_such_file"), std::nullopt);
}

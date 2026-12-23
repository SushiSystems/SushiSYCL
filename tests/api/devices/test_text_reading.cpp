/**************************************************************************/
/* test_text_reading.cpp                                                  */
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
 * @file test_text_reading.cpp
 * @brief Tests how a text of the library reaches a string of the program.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/text_reading.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <string>

using SushiSYCL::Status;
using SushiSYCL::Api::read_text;
using SushiSYCL::Api::TextRoom;

namespace
{
    /// @brief Holds a text and counts how often it is read.
    struct CountedText
    {
            std::string text; /**< Holds the text. */
            int reads = 0;    /**< Counts the reads. */

            /// @brief Writes as much of the text as @p room takes.
            Status operator()(TextRoom room, std::size_t& size)
            {
                ++reads;
                size = text.size();
                std::copy_n(text.data(), std::min(size, room.capacity), room.text);
                return Status::Ok;
            }
    };
} // namespace

TEST(Small_TextReading, ReadsAShortTextWithOneCall)
{
    CountedText source{std::string(128, 'a')};
    std::string text;
    EXPECT_EQ(read_text(text,
                        [&source](TextRoom room, std::size_t& size)
                        {
                            return source(room, size);
                        }),
              Status::Ok);
    EXPECT_EQ(text, source.text);
    EXPECT_EQ(source.reads, 1);
}

TEST(Small_TextReading, ReadsALongTextWithTwoCalls)
{
    CountedText source{std::string(129, 'b')};
    std::string text;
    EXPECT_EQ(read_text(text,
                        [&source](TextRoom room, std::size_t& size)
                        {
                            return source(room, size);
                        }),
              Status::Ok);
    EXPECT_EQ(text, source.text);
    EXPECT_EQ(source.reads, 2);
}

TEST(Small_TextReading, LeavesNoTextBehindAFailure)
{
    std::string text = "before";
    EXPECT_EQ(read_text(text,
                        [](TextRoom, std::size_t&)
                        {
                            return Status::Unsupported;
                        }),
              Status::Unsupported);
    EXPECT_TRUE(text.empty());
}

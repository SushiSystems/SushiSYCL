/**************************************************************************/
/* test_copies.cpp                                                        */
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
 * @file test_copies.cpp
 * @brief Tests the copies and the sets of a host stream.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <memory>
#include <numeric>
#include <vector>

#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Returns eight bytes of 0xFF after a set of @p count elements of @p pattern.
    std::vector<std::uint8_t> bytes_after_set(SetPattern pattern, std::size_t count)
    {
        const std::unique_ptr<Context> context = open_host(1);
        const std::unique_ptr<Stream> stream = context->create_stream().value();
        alignas(4) std::uint8_t bytes[8];
        std::memset(bytes, 0xFF, sizeof(bytes));
        EXPECT_EQ(stream->set(bytes, pattern, count), Status::Ok);
        EXPECT_EQ(stream->synchronise(), Status::Ok);
        return {std::begin(bytes), std::end(bytes)};
    }

    using Bytes = std::vector<std::uint8_t>;
} // namespace

TEST(Medium_HostCopies, CopyEveryByte)
{
    const std::unique_ptr<Context> context = open_host(2);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    std::vector<int> source(1000);
    std::iota(source.begin(), source.end(), 0);
    std::vector<int> destination(source.size(), -1);
    ASSERT_EQ(stream->copy(destination.data(), source.data(), source.size() * sizeof(int)),
              Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_EQ(destination, source);
}

TEST(Medium_HostCopies, SetElementsOfOneTwoAndFourBytes)
{
    EXPECT_EQ(bytes_after_set({0xAB, 1}, 3),
              (Bytes{0xAB, 0xAB, 0xAB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}));
    EXPECT_EQ(bytes_after_set({0x0101, 2}, 3), (Bytes{1, 1, 1, 1, 1, 1, 0xFF, 0xFF}));
    EXPECT_EQ(bytes_after_set({0x02020202, 4}, 1), (Bytes{2, 2, 2, 2, 0xFF, 0xFF, 0xFF, 0xFF}));
}

TEST(Medium_HostCopies, CopyRowsThatLieApart)
{
    const std::unique_ptr<Context> context = open_host(1);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    // Two slices of two rows: "ab" and "cd", then "ef" and "gh", with a dot after each row.
    const char source[] = "ab.cd.......ef.gh.......";
    char destination[9] = "--------";
    StridedCopy copy;
    copy.destination = destination;
    copy.source = source;
    copy.row_size = 2;
    copy.row_count = 2;
    copy.slice_count = 2;
    copy.destination_row_stride = 2;
    copy.destination_slice_stride = 4;
    copy.source_row_stride = 3;
    copy.source_slice_stride = 12;
    ASSERT_EQ(stream->copy_strided(copy), Status::Ok);
    ASSERT_EQ(stream->synchronise(), Status::Ok);
    EXPECT_STREQ(destination, "abcdefgh");
}

/**************************************************************************/
/* test_parts.cpp                                                         */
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
 * @file test_parts.cpp
 * @brief Tests buffers that show the bytes of another one.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/buffer.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <numeric>
#include <vector>

#include <SushiSYCL/accessors/host_accessor.hpp>

namespace
{
    /// @brief Returns 0, 1, ... for @p count numbers.
    std::vector<int> counted(std::size_t count)
    {
        std::vector<int> numbers(count);
        std::iota(numbers.begin(), numbers.end(), 0);
        return numbers;
    }

    /// @brief Returns whether a buffer refuses the @p extent elements of @p whole from @p first on.
    template <int Dimensions>
    bool refuses(sycl::buffer<int, Dimensions>& whole, sycl::id<Dimensions> first,
                 sycl::range<Dimensions> extent)
    {
        try
        {
            const sycl::buffer<int, Dimensions> part(whole, first, extent);
            return false;
        }
        catch (const sycl::exception& error)
        {
            return error.code() == sycl::errc::invalid;
        }
    }
} // namespace

TEST(Small_BufferParts, ShowTheElementsFromAPlaceOn)
{
    std::vector<int> numbers = counted(12);
    {
        sycl::buffer<int, 2> whole(numbers.data(), sycl::range<2>(3, 4));
        sycl::buffer<int, 2> rows(whole, {1, 0}, {2, 4});
        sycl::buffer<int, 2> piece(whole, {2, 1}, {1, 2});
        EXPECT_TRUE(rows.is_sub_buffer());
        EXPECT_EQ(rows.size(), 8U);
        sycl::host_accessor held(rows);
        EXPECT_EQ(held[0][1], 5);
        held[1][3] = 50;
        EXPECT_EQ(sycl::host_accessor(piece, sycl::read_only)[0][1], 10);
    }
    EXPECT_EQ(numbers[11], 50);
}

TEST(Small_BufferParts, RefuseWhatTheBufferDoesNotHave)
{
    sycl::buffer<int, 2> whole(sycl::range<2>(3, 4));
    sycl::buffer<int, 2> part(whole, {1, 0}, {2, 4});
    EXPECT_TRUE(refuses<2>(whole, {2, 0}, {2, 4}));
    EXPECT_TRUE(refuses<2>(whole, {0, 0}, {2, 3}));
    EXPECT_TRUE(refuses<2>(whole, {4, 0}, {0, 4}));
    EXPECT_TRUE(refuses<2>(part, {0, 0}, {1, 4}));
    EXPECT_FALSE(refuses<2>(whole, {0, 1}, {1, 3}));
}

TEST(Small_BufferParts, ShowTheSameBytesAsAnotherType)
{
    std::vector<std::uint32_t> numbers{0x00010002U, 0x00030004U};
    sycl::buffer buffer(numbers);
    auto halves = buffer.reinterpret<std::uint16_t>();
    auto square = buffer.reinterpret<std::uint16_t>(sycl::range<2>(2, 2));
    auto same = buffer.reinterpret<std::int32_t>();
    EXPECT_EQ(halves.size(), 4U);
    EXPECT_EQ(square.get_range(), sycl::range<2>(2, 2));
    EXPECT_EQ(same.get_range(), sycl::range<1>(2));
    sycl::host_accessor{halves}[0] = 7;
    EXPECT_EQ(sycl::host_accessor(square, sycl::read_only)[0][0], 7);
    EXPECT_EQ(sycl::host_accessor(buffer, sycl::read_only)[0], 0x00010007U);
}

TEST(Small_BufferParts, RefuseATypeWithAnotherNumberOfBytes)
{
    sycl::buffer<char> buffer(5);
    EXPECT_THROW(static_cast<void>(buffer.reinterpret<int>()), sycl::exception);
    EXPECT_THROW(static_cast<void>(buffer.reinterpret<char>(sycl::range<1>(6))), sycl::exception);
}

TEST(Small_BufferParts, HandTheirElementsToAPlaceOfTheirOwn)
{
    std::vector<int> all = counted(6);
    std::vector<int> middle(2);
    {
        sycl::buffer<int> whole(all.begin(), all.end());
        sycl::buffer<int> part(whole, 2, 2);
        part.set_final_data(middle.begin());
        sycl::host_accessor{whole}[0] = 1;
    }
    EXPECT_EQ(middle, (std::vector<int>{2, 3}));
}

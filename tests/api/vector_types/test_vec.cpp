/**************************************************************************/
/* test_vec.cpp                                                           */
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
 * @file test_vec.cpp
 * @brief Tests how a vector is made, laid out, read and written.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/vec.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <type_traits>

#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/vector_types/rounding_mode.hpp>

using sycl::vec;

static_assert(std::is_trivially_copyable_v<vec<float, 4>>);
static_assert(std::is_trivially_default_constructible_v<vec<float, 4>>);
static_assert(sizeof(vec<float, 3>) == 16 && alignof(vec<float, 3>) == 16);
static_assert(alignof(vec<char, 2>) == 2 && alignof(vec<double, 8>) == 64);
static_assert(alignof(vec<double, 16>) == 64 && sizeof(vec<double, 16>) == 128);

static_assert(!std::is_convertible_v<float, vec<float, 2>>);
static_assert(std::is_convertible_v<float, vec<float, 1>>);
static_assert(std::is_same_v<decltype(vec(1, 2, 3)), vec<int, 3>>);
static_assert(vec<int, 4>(7)[3] == 7);
static_assert(vec<int, 4>(vec<int, 2>(1, 2), 3, 4)[2] == 3);

/// @brief Assigns one value to every place.
constexpr int assigned()
{
    vec<int, 3> numbers(1, 2, 3);
    numbers = 5;
    numbers[1] = 6;
    return numbers[0] * 100 + numbers[1] * 10 + numbers[2];
}
static_assert(assigned() == 565);

TEST(Small_Vec, ReadsAndWritesThroughPointersThatNameTheirMemory)
{
    float numbers[] = {1, 2, 3, 4, 5, 6};
    const auto from =
        sycl::address_space_cast<sycl::access::address_space::global_space,
                                 sycl::access::decorated::no>(static_cast<const float*>(numbers));
    const auto to = sycl::address_space_cast<sycl::access::address_space::global_space,
                                             sycl::access::decorated::no>(numbers);
    vec<float, 2> pair(0.0F);
    pair.load(2, from);
    EXPECT_EQ(pair[0], 5.0F);
    EXPECT_EQ(pair[1], 6.0F);
    pair.swizzle<1, 0>().load(0, from);
    EXPECT_EQ(pair[0], 2.0F);
    EXPECT_EQ(pair[1], 1.0F);
    pair.store(1, to);
    EXPECT_EQ(numbers[2], 2.0F);
    EXPECT_EQ(numbers[3], 1.0F);
}

TEST(Small_Vec, LiesInAnArrayElementAfterElement)
{
    vec<std::int32_t, 4> rows[2] = {vec<std::int32_t, 4>(1, 2, 3, 4),
                                    vec<std::int32_t, 4>(5, 6, 7, 8)};
    std::int32_t numbers[8];
    std::memcpy(numbers, rows, sizeof(rows));
    EXPECT_EQ(numbers[3], 4);
    EXPECT_EQ(numbers[6], 7);
}

TEST(Small_Vec, ConvertsWithTheRoundingAProgramAsksFor)
{
    const vec<float, 2> numbers(2.5F, -2.5F);
    const vec<int, 2> up = numbers.convert<int, sycl::rounding_mode::rtp>();
    EXPECT_EQ(up[0], 3);
    EXPECT_EQ(up[1], -2);
    const vec<int, 2> plain = numbers.convert<int>();
    EXPECT_EQ(plain[0], 2);
    EXPECT_EQ(plain[1], -2);
}

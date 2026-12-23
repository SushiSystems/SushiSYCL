/**************************************************************************/
/* test_integer_functions.cpp                                             */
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
 * @file test_integer_functions.cpp
 * @brief Tests the integer functions for one integer and for several.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/integer_functions.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

#include <SushiSYCL/vector_types/marray_aliases.hpp>
#include <SushiSYCL/vector_types/vec_aliases.hpp>

namespace
{
    using Bytes = sycl::vec<std::uint8_t, 2>;
}

TEST(Small_IntegerMath, CountsBitsAndFindsMagnitudes)
{
    const sycl::int2 numbers(-8, 6);
    EXPECT_EQ(sycl::abs(-8), 8);
    EXPECT_EQ(sycl::abs(numbers)[0], 8);
    EXPECT_EQ(sycl::clz(numbers)[1], 29);
    EXPECT_EQ(sycl::ctz(numbers)[0], 3);
    EXPECT_EQ(sycl::popcount(sycl::mint3(7))[2], 3);
}

TEST(Small_IntegerMath, CombinesTwoIntegers)
{
    const Bytes left(std::uint8_t{200}, std::uint8_t{3});
    const Bytes right(std::uint8_t{100}, std::uint8_t{6});
    EXPECT_EQ(sycl::abs_diff(left, right)[1], 3);
    EXPECT_EQ(sycl::add_sat(left, right)[0], 255);
    EXPECT_EQ(sycl::sub_sat(left, right)[1], 0);
    EXPECT_EQ(sycl::hadd(left, right)[1], 4);
    EXPECT_EQ(sycl::rhadd(left, right)[1], 5);
    EXPECT_EQ(sycl::mul_hi(left, right)[0], 78);
    EXPECT_EQ(sycl::rotate(left, right)[1], 192);
    EXPECT_EQ(sycl::mul_hi(1 << 30, 8), 2);
}

TEST(Small_IntegerMath, CombinesThreeIntegers)
{
    const sycl::mint2 numbers(1 << 30, 3);
    const sycl::mint2 eights(8);
    EXPECT_EQ(sycl::mad_hi(numbers, eights, eights)[0], 10);
    EXPECT_EQ(sycl::mad_sat(numbers, eights, eights)[0], std::numeric_limits<std::int32_t>::max());
    EXPECT_EQ(sycl::mad_sat(numbers, eights, eights)[1], 32);
    EXPECT_EQ(sycl::mad24(-3, 1000, 1), -2999);
    EXPECT_EQ(sycl::mul24(sycl::uint2(3U), sycl::uint2(5U))[1], 15U);
}

TEST(Small_IntegerMath, JoinsTwoIntegersIntoALargerOne)
{
    const sycl::long2 joined = sycl::upsample(sycl::int2(1, -1), sycl::uint2(2U));
    EXPECT_EQ(joined[0], 0x1'0000'0002);
    EXPECT_EQ(joined[1], -0xFFFF'FFFELL);
    EXPECT_EQ(sycl::upsample(std::uint8_t{1}, std::uint8_t{2}), std::uint16_t{0x102});
}

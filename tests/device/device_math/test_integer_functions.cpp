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
 * @brief Tests the integer functions against arithmetic with more bits.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/integer_functions.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <bit>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace DeviceMath = SushiSYCL::DeviceMath;

namespace
{
    /// @brief Returns the 8-bit number nearest to @p exact.
    template <typename Number>
    int within(int exact)
    {
        return std::clamp(exact, int{DeviceMath::K_SMALLEST<Number>},
                          int{DeviceMath::K_LARGEST<Number>});
    }

    /// @brief Returns @p exact divided by 2, rounded down.
    int half_of(int exact)
    {
        return exact >= 0 ? exact / 2 : -((1 - exact) / 2);
    }

    /// @brief Counts the pairs of 8-bit numbers for which @p is_wrong answers yes.
    template <typename Number, typename Question>
    int count_pairs(const Question& is_wrong)
    {
        int count = 0;
        for (int x = DeviceMath::K_SMALLEST<Number>; x <= DeviceMath::K_LARGEST<Number>; ++x)
        {
            for (int y = DeviceMath::K_SMALLEST<Number>; y <= DeviceMath::K_LARGEST<Number>; ++y)
            {
                count += is_wrong(x, y) ? 1 : 0;
            }
        }
        return count;
    }

    /// @brief Counts the set bits of @p bits one by one.
    int count_bits(unsigned int bits)
    {
        int count = 0;
        for (; bits != 0; bits >>= 1)
        {
            count += static_cast<int>(bits & 1U);
        }
        return count;
    }

    /// @brief Runs each test with both kinds of 8-bit numbers, all of whose pairs are tried.
    template <typename Number>
    class Small_IntegerFunctions : public ::testing::Test
    {
    };

    using Bytes = ::testing::Types<std::int8_t, std::uint8_t>;
} // namespace

TYPED_TEST_SUITE(Small_IntegerFunctions, Bytes);

TYPED_TEST(Small_IntegerFunctions, StayAtTheEndOfTheTypeWhenTheySaturate)
{
    using Number = TypeParam;
    EXPECT_EQ(count_pairs<Number>(
                  [](int x, int y)
                  {
                      const auto left = static_cast<Number>(x);
                      const auto right = static_cast<Number>(y);
                      return DeviceMath::AddSat{}(left, right) != within<Number>(x + y) ||
                             DeviceMath::SubSat{}(left, right) != within<Number>(x - y);
                  }),
              0);
}

TYPED_TEST(Small_IntegerFunctions, FindTheMiddleOfEveryPair)
{
    using Number = TypeParam;
    EXPECT_EQ(count_pairs<Number>(
                  [](int x, int y)
                  {
                      const auto left = static_cast<Number>(x);
                      const auto right = static_cast<Number>(y);
                      return DeviceMath::Hadd{}(left, right) != half_of(x + y) ||
                             DeviceMath::Rhadd{}(left, right) != half_of(x + y + 1);
                  }),
              0);
}

TYPED_TEST(Small_IntegerFunctions, FindTheDistanceAndTheUpperHalfOfTheProduct)
{
    using Number = TypeParam;
    EXPECT_EQ(count_pairs<Number>(
                  [](int x, int y)
                  {
                      const auto left = static_cast<Number>(x);
                      const auto right = static_cast<Number>(y);
                      const int distance = x < y ? y - x : x - y;
                      const int low = (x * y) & 0xFF;
                      return DeviceMath::AbsDiff{}(left, right) != static_cast<Number>(distance) ||
                             DeviceMath::MulHi{}(left, right) != (x * y - low) / 256;
                  }),
              0);
}

TYPED_TEST(Small_IntegerFunctions, CountTheBitsOfEveryNumber)
{
    using Number = TypeParam;
    EXPECT_EQ(count_pairs<Number>(
                  [](int x, int y)
                  {
                      const auto number = static_cast<Number>(x);
                      const unsigned int bits = static_cast<unsigned int>(x) & 0xFFU;
                      const unsigned int after = bits == 0 ? 0xFFU : (bits & (~bits + 1U)) - 1U;
                      const bool is_first = y == 0;
                      return is_first && (DeviceMath::Popcount{}(number) != count_bits(bits) ||
                                          DeviceMath::Ctz{}(number) != count_bits(after) ||
                                          DeviceMath::Clz{}(number) !=
                                              8 - static_cast<int>(std::bit_width(bits)));
                  }),
              0);
}

TEST(Small_Multiplying, AddsToTheProductOfTwoIntegers)
{
    EXPECT_EQ(DeviceMath::MadHi{}(std::int32_t{1 << 30}, std::int32_t{8}, std::int32_t{5}), 7);
    EXPECT_EQ(DeviceMath::MadHi{}(std::uint8_t{255}, std::uint8_t{255}, std::uint8_t{2}), 0);
    EXPECT_EQ(DeviceMath::MadSat{}(std::int8_t{10}, std::int8_t{12}, std::int8_t{7}), 127);
    EXPECT_EQ(DeviceMath::MadSat{}(std::int8_t{10}, std::int8_t{12}, std::int8_t{8}), 127);
    EXPECT_EQ(DeviceMath::MadSat{}(std::int8_t{-10}, std::int8_t{12}, std::int8_t{-9}), -128);
    EXPECT_EQ(DeviceMath::MadSat{}(std::int8_t{-10}, std::int8_t{12}, std::int8_t{9}), -111);
}

static_assert(DeviceMath::Abs{}(-5) == 5 && DeviceMath::Abs{}(5U) == 5U);
static_assert(DeviceMath::Abs{}(std::numeric_limits<std::int64_t>::min()) ==
              std::numeric_limits<std::int64_t>::min());

static_assert(DeviceMath::K_LARGEST<std::int64_t> == std::numeric_limits<std::int64_t>::max());
static_assert(DeviceMath::K_SMALLEST<std::int16_t> == std::numeric_limits<std::int16_t>::min());
static_assert(DeviceMath::K_LARGEST<std::uint32_t> == std::numeric_limits<std::uint32_t>::max());
static_assert(DeviceMath::K_SMALLEST<std::uint64_t> == 0);

static_assert(DeviceMath::MulHi{}(~std::uint64_t{0}, ~std::uint64_t{0}) == ~std::uint64_t{1});
static_assert(DeviceMath::MulHi{}(std::int64_t{-1}, std::int64_t{1}) == -1);
static_assert(DeviceMath::MadSat{}(std::int64_t{1} << 62, std::int64_t{2}, std::int64_t{-1}) ==
              std::numeric_limits<std::int64_t>::max());
static_assert(DeviceMath::MadSat{}(~std::uint64_t{0}, ~std::uint64_t{0}, ~std::uint64_t{0}) ==
              ~std::uint64_t{0});

static_assert(DeviceMath::Clz{}(std::uint64_t{1}) == 63 && DeviceMath::Clz{}(0) == 32);
static_assert(DeviceMath::Ctz{}(std::int64_t{1} << 40) == 40 && DeviceMath::Ctz{}(0U) == 32);

static_assert(DeviceMath::Rotate{}(std::uint8_t{0b10010110}, std::uint8_t{3}) == 0b10110100);
static_assert(DeviceMath::Rotate{}(0x80000001U, 0U) == 0x80000001U);
static_assert(DeviceMath::Rotate{}(0x80000001U, 33U) == 3U);
static_assert(DeviceMath::Rotate{}(std::int32_t{-2}, std::int32_t{-1}) == 0x7FFFFFFF);

static_assert(DeviceMath::Upsample{}(std::int8_t{-1}, std::uint8_t{2}) == std::int16_t{-254});
static_assert(DeviceMath::Upsample{}(1U, 2U) == 0x1'0000'0002U);
static_assert(std::is_same_v<decltype(DeviceMath::Upsample{}(1, 2U)), std::int64_t>);

static_assert(DeviceMath::Mul24{}(-3, 1000) == -3000);
static_assert(DeviceMath::Mul24{}(0xFFFFFFU, 0xFFFFFFU) == 0xFE000001U);
static_assert(DeviceMath::Mad24{}(-3, 1000, 1) == -2999);

static_assert(std::is_same_v<DeviceMath::IntegerLike<float, true>, std::int32_t>);
static_assert(std::is_same_v<DeviceMath::ProductOf<std::uint16_t>, std::uint32_t>);

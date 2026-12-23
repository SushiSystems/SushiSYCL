/**************************************************************************/
/* test_convert_number.cpp                                                */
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
 * @file test_convert_number.cpp
 * @brief Tests how a number is rounded on its way to another type.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/convert_number.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/half_limits.hpp>
#include <SushiSYCL/vector_types/rounding_mode.hpp>

using sycl::half;
using sycl::rounding_mode;

namespace
{
    /// @brief Returns @p value as a @p To, rounded as @p Mode says.
    template <typename To, rounding_mode Mode, typename From>
    To converted(From value)
    {
        return SushiSYCL::Api::convert_number<To, Mode>(value);
    }
} // namespace

TEST(Small_ConvertNumber, RoundsToAWholeNumberInEachDirection)
{
    EXPECT_EQ((converted<int, rounding_mode::automatic>(-2.5F)), -2);
    EXPECT_EQ((converted<int, rounding_mode::rtz>(-2.7F)), -2);
    EXPECT_EQ((converted<int, rounding_mode::rte>(2.5F)), 2);
    EXPECT_EQ((converted<int, rounding_mode::rte>(3.5)), 4);
    EXPECT_EQ((converted<int, rounding_mode::rtp>(2.1F)), 3);
    EXPECT_EQ((converted<int, rounding_mode::rtp>(-2.9F)), -2);
    EXPECT_EQ((converted<int, rounding_mode::rtn>(half(-2.25F))), -3);
}

TEST(Small_ConvertNumber, RoundsAnIntegerAFloatDoesNotHold)
{
    // 2 to the power 24 and the number after it that a float holds are 2 apart.
    EXPECT_EQ((converted<float, rounding_mode::automatic>(16777217)), 16777216.0F);
    EXPECT_EQ((converted<float, rounding_mode::rte>(16777219)), 16777220.0F);
    EXPECT_EQ((converted<float, rounding_mode::rtz>(16777219)), 16777218.0F);
    EXPECT_EQ((converted<float, rounding_mode::rtp>(16777217)), 16777218.0F);
    EXPECT_EQ((converted<float, rounding_mode::rtn>(16777219)), 16777218.0F);
    EXPECT_EQ((converted<float, rounding_mode::rtz>(-16777219)), -16777218.0F);
    EXPECT_EQ((converted<float, rounding_mode::rtn>(-16777217)), -16777218.0F);
    EXPECT_EQ((converted<float, rounding_mode::rtp>(-16777219)), -16777218.0F);
}

TEST(Small_ConvertNumber, RoundsTheLargestIntegersOfEachType)
{
    constexpr auto K_LARGEST = std::numeric_limits<std::uint64_t>::max();
    EXPECT_EQ((converted<float, rounding_mode::rte>(K_LARGEST)), 0x1p64F);
    EXPECT_EQ((converted<float, rounding_mode::rtz>(K_LARGEST)), 0x1.fffffep63F);
    EXPECT_EQ((converted<double, rounding_mode::rtn>(std::numeric_limits<std::int64_t>::max())),
              0x1.fffffffffffffp62);
    EXPECT_EQ((converted<double, rounding_mode::rtn>(std::numeric_limits<std::int64_t>::min())),
              -0x1p63);
}

TEST(Small_ConvertNumber, RoundsToASmallerFloatingPointType)
{
    // The float nearest to 0.1 is above it.
    EXPECT_EQ((converted<float, rounding_mode::rte>(0.1)), 0.1F);
    EXPECT_EQ((converted<float, rounding_mode::rtp>(0.1)), 0.1F);
    EXPECT_EQ((converted<float, rounding_mode::rtn>(0.1)), std::nextafter(0.1F, 0.0F));
    EXPECT_EQ((converted<float, rounding_mode::rtz>(-0.1)), -std::nextafter(0.1F, 0.0F));
    EXPECT_EQ((converted<half, rounding_mode::rte>(1e6)), std::numeric_limits<half>::infinity());
    EXPECT_EQ((converted<half, rounding_mode::rtz>(1e6)), half(65504));
    EXPECT_EQ((converted<half, rounding_mode::rtn>(-1e6)), -std::numeric_limits<half>::infinity());
    EXPECT_EQ((converted<double, rounding_mode::rtn>(half(0.5F))), 0.5);
}

TEST(Small_ConvertNumber, LeavesInfinityAndNaN)
{
    constexpr double K_INFINITY = std::numeric_limits<double>::infinity();
    EXPECT_EQ((converted<float, rounding_mode::rtz>(K_INFINITY)),
              std::numeric_limits<float>::infinity());
    EXPECT_TRUE(
        std::isnan(converted<float, rounding_mode::rtp>(std::numeric_limits<double>::quiet_NaN())));
}

TEST(Small_ConvertNumber, CastsBetweenIntegersAndToBool)
{
    EXPECT_EQ((converted<std::uint8_t, rounding_mode::rtp>(300)), 44);
    EXPECT_TRUE((converted<bool, rounding_mode::rtz>(0.25F)));
    EXPECT_EQ((converted<int, rounding_mode::automatic>(std::byte{200})), 200);
    EXPECT_EQ((converted<std::byte, rounding_mode::automatic>(7)), std::byte{7});
}

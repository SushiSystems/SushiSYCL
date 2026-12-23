/**************************************************************************/
/* test_host_half.cpp                                                     */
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
 * @file test_host_half.cpp
 * @brief Tests the conversions between 16-bit numbers and larger ones.
 * @author Mustafa Garip
 * @see tests/device/target_host/README.md
 */

#include <SushiSYCL/target_host/host_half.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>

using SushiSYCL::TargetHost::HostHalf;

namespace
{
    constexpr std::uint16_t K_INFINITY = 0x7C00;
    constexpr std::uint16_t K_LARGEST = 0x7BFF;

    /// @brief Returns the number the bits stand for, computed from its fields.
    double number_of(std::uint16_t bits)
    {
        const int exponent = bits >> 10 & 0x1F;
        const int fraction = bits & 0x3FF;
        const double sign = (bits & 0x8000) != 0 ? -1.0 : 1.0;
        return exponent == 0 ? sign * std::ldexp(fraction, -24)
                             : sign * std::ldexp(1024 + fraction, exponent - 25);
    }

    /// @brief Counts the finite numbers that widen to another one than their fields give.
    int count_wrong_widenings()
    {
        int wrong = 0;
        for (std::uint32_t bits = 0; bits <= 0xFFFF; ++bits)
        {
            const auto half = static_cast<std::uint16_t>(bits);
            const bool is_finite = (half & K_INFINITY) != K_INFINITY;
            const bool is_right =
                static_cast<double>(HostHalf::widen_half(half)) == number_of(half);
            wrong += is_finite && !is_right ? 1 : 0;
        }
        return wrong;
    }

    /**
     * @brief Counts the wrong roundings around the middle of every two neighbours.
     *
     * The middle goes to the even one, and the @p Number beside it on either side to its neighbour.
     */
    template <typename Number>
    int count_wrong_roundings()
    {
        int wrong = 0;
        for (std::uint32_t bits = 0; bits < K_LARGEST; ++bits)
        {
            const auto below = static_cast<std::uint16_t>(bits);
            const auto above = static_cast<std::uint16_t>(bits + 1);
            const auto middle = static_cast<Number>((number_of(below) + number_of(above)) / 2);
            const std::uint16_t even = (below & 1) == 0 ? below : above;
            const Number before = std::nextafter(middle, Number(0));
            const Number after = std::nextafter(middle, Number(100000));
            wrong += HostHalf::narrow_to_half(middle) == even ? 0 : 1;
            wrong += HostHalf::narrow_to_half(before) == below ? 0 : 1;
            wrong += HostHalf::narrow_to_half(after) == above ? 0 : 1;
        }
        return wrong;
    }
} // namespace

TEST(Small_HostHalf, WidensEveryFiniteNumberExactly)
{
    EXPECT_EQ(count_wrong_widenings(), 0);
}

TEST(Small_HostHalf, WidensInfinityAndKeepsANanANan)
{
    EXPECT_EQ(HostHalf::widen_half(K_INFINITY), std::numeric_limits<float>::infinity());
    EXPECT_EQ(HostHalf::widen_half(0xFC00), -std::numeric_limits<float>::infinity());
    EXPECT_TRUE(std::isnan(HostHalf::widen_half(0x7E00)));
    EXPECT_TRUE(std::isnan(HostHalf::widen_half(0x7C01)));
}

TEST(Small_HostHalf, RoundsAFloatToTheNearestAndTheEvenOfTwo)
{
    EXPECT_EQ(count_wrong_roundings<float>(), 0);
}

TEST(Small_HostHalf, RoundsADoubleToTheNearestAndTheEvenOfTwo)
{
    EXPECT_EQ(count_wrong_roundings<double>(), 0);
}

TEST(Small_HostHalf, RoundsADoubleOnce)
{
    // As a float this number would be the middle of 1 and the number after it.
    const double above_the_middle = 1.0 + std::ldexp(1.0, -11) + std::ldexp(1.0, -40);
    EXPECT_EQ(HostHalf::narrow_to_half(above_the_middle), 0x3C01);
}

TEST(Small_HostHalf, TurnsANumberPastTheLargestIntoInfinity)
{
    EXPECT_EQ(HostHalf::narrow_to_half(65519.0F), K_LARGEST);
    EXPECT_EQ(HostHalf::narrow_to_half(65520.0F), K_INFINITY);
    EXPECT_EQ(HostHalf::narrow_to_half(65519.999), K_LARGEST);
    EXPECT_EQ(HostHalf::narrow_to_half(65520.0), K_INFINITY);
    EXPECT_EQ(HostHalf::narrow_to_half(-1e300), 0xFC00);
}

TEST(Small_HostHalf, KeepsTheSignOfZeroAndTheMarkOfANan)
{
    EXPECT_EQ(HostHalf::narrow_to_half(-0.0F), 0x8000);
    EXPECT_EQ(HostHalf::narrow_to_half(-1e-300), 0x8000);
    EXPECT_EQ(HostHalf::narrow_to_half(std::numeric_limits<float>::quiet_NaN()) & 0x7E00, 0x7E00);
    EXPECT_EQ(HostHalf::narrow_to_half(std::numeric_limits<double>::quiet_NaN()) & 0x7E00, 0x7E00);
}

static_assert(HostHalf::widen_half(0x3C00) == 1.0F);
static_assert(HostHalf::narrow_to_half(-2.0F) == 0xC000);
static_assert(HostHalf::narrow_to_half(0.5) == 0x3800);

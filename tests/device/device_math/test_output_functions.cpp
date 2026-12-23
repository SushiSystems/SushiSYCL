/**************************************************************************/
/* test_output_functions.cpp                                              */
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
 * @file test_output_functions.cpp
 * @brief Tests the functions that give a second result.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/output_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/half.hpp>

namespace DeviceMath = SushiSYCL::DeviceMath;
using DeviceMath::Half;
using FloatLimits = std::numeric_limits<float>;

namespace
{
    /// @brief Holds numbers of every size, negative ones among them.
    constexpr double K_NUMBERS[] = {0.0,  -0.0,   1.0,    -1.0,   0.75,          -2.5,
                                    1000, 1e-310, 5e-324, -1e308, 123456789.125, 0.1};

    /// @brief Holds what a function returns and what it writes.
    template <typename Second>
    struct Pair
    {
            float first;
            Second second;
    };

    /// @brief Calls @p Function with @p operands and returns both of its results.
    template <typename Function, typename Second, typename... Operands>
    Pair<Second> both_of(Operands... operands)
    {
        Pair<Second> results{};
        results.first = Function{}(operands..., results.second);
        return results;
    }
} // namespace

TEST(Small_OutputFunctions, FractStaysBelowOne)
{
    const Pair<float> above = both_of<DeviceMath::Fract, float>(1.25F);
    EXPECT_EQ(above.first, 0.25F);
    EXPECT_EQ(above.second, 1.0F);
    const Pair<float> below = both_of<DeviceMath::Fract, float>(-0.25F);
    EXPECT_EQ(below.first, 0.75F);
    EXPECT_EQ(below.second, -1.0F);
    const Pair<float> tiny = both_of<DeviceMath::Fract, float>(-1e-30F);
    EXPECT_EQ(tiny.first, std::nextafter(1.0F, 0.0F));
    EXPECT_EQ(tiny.second, -1.0F);
}

TEST(Small_OutputFunctions, FrexpSplitsAsTheStandardLibraryDoes)
{
    for (const double number : K_NUMBERS)
    {
        SCOPED_TRACE(number);
        int exponent = -1;
        int expected_exponent = -1;
        const double fraction = DeviceMath::Frexp{}(number, exponent);
        EXPECT_EQ(fraction, std::frexp(number, &expected_exponent));
        EXPECT_EQ(exponent, expected_exponent);
    }
}

TEST(Small_OutputFunctions, FrexpGivesBackANumberThatIsNotFinite)
{
    const Pair<int> split = both_of<DeviceMath::Frexp, int>(FloatLimits::infinity());
    EXPECT_EQ(split.first, FloatLimits::infinity());
    EXPECT_EQ(split.second, 0);
}

TEST(Small_OutputFunctions, ModfSplitsAsTheStandardLibraryDoes)
{
    for (const double number : K_NUMBERS)
    {
        SCOPED_TRACE(number);
        double whole = -1;
        double expected_whole = -1;
        const double rest = DeviceMath::Modf{}(number, whole);
        const double expected_rest = std::modf(number, &expected_whole);
        EXPECT_EQ(rest, expected_rest);
        EXPECT_EQ(whole, expected_whole);
        EXPECT_EQ(std::signbit(rest), std::signbit(expected_rest));
    }
}

TEST(Small_OutputFunctions, ModfOfInfinityLeavesNoRest)
{
    const Pair<float> split = both_of<DeviceMath::Modf, float>(-FloatLimits::infinity());
    EXPECT_EQ(split.first, 0.0F);
    EXPECT_TRUE(std::signbit(split.first));
    EXPECT_EQ(split.second, -FloatLimits::infinity());
}

TEST(Small_OutputFunctions, LgammaRTellsTheSignOfTheGammaFunction)
{
    const Pair<int> above_zero = both_of<DeviceMath::LgammaR, int>(3.0F);
    EXPECT_FLOAT_EQ(above_zero.first, std::log(2.0F));
    EXPECT_EQ(above_zero.second, 1);
    EXPECT_EQ((both_of<DeviceMath::LgammaR, int>(-0.5F).second), -1);
    EXPECT_EQ((both_of<DeviceMath::LgammaR, int>(-1.5F).second), 1);
    EXPECT_EQ((both_of<DeviceMath::LgammaR, int>(-2.5F).second), -1);
    EXPECT_EQ((both_of<DeviceMath::LgammaR, int>(-0.0F).second), -1);
}

TEST(Small_OutputFunctions, RemquoWritesTheEndOfTheQuotient)
{
    const Pair<int> small = both_of<DeviceMath::Remquo, int>(29.0F, 3.0F);
    EXPECT_EQ(small.first, -1.0F);
    EXPECT_EQ(small.second, 10);
    const Pair<int> negative = both_of<DeviceMath::Remquo, int>(-29.0F, 3.0F);
    EXPECT_EQ(negative.first, 1.0F);
    EXPECT_EQ(negative.second, -10);
    const Pair<int> large = both_of<DeviceMath::Remquo, int>(3001.0F, -3.0F);
    EXPECT_EQ(large.first, 1.0F);
    EXPECT_EQ(large.second, -(1000 % 128));
    EXPECT_TRUE(std::isnan(both_of<DeviceMath::Remquo, int>(1.0F, 0.0F).first));
}

TEST(Small_OutputFunctions, SincosReturnsBothForEveryNumber)
{
    double precise_cosine = 0;
    EXPECT_DOUBLE_EQ(DeviceMath::Sincos{}(0.75, precise_cosine), std::sin(0.75));
    EXPECT_DOUBLE_EQ(precise_cosine, std::cos(0.75));
    Half narrow_cosine(0);
    EXPECT_EQ(DeviceMath::Sincos{}(Half(0.75F), narrow_cosine), Half(std::sin(0.75F)));
    EXPECT_EQ(narrow_cosine, Half(std::cos(0.75F)));
}

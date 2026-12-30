/**************************************************************************/
/* test_scaled_functions.cpp                                              */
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
 * @file test_scaled_functions.cpp
 * @brief Tests the exponentials that are multiplied before they overflow.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/scaled_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace DeviceMath = SushiSYCL::DeviceMath;

namespace
{
    /// @brief Is a power whose exponential is over the largest `double`, and half of it is not.
    constexpr double K_LARGE = 710;

    /// @brief Returns half of `e` to the power @ref K_LARGE.
    double half_of_the_large_exponential()
    {
        return std::exp(K_LARGE - std::log(2.0));
    }
} // namespace

TEST(Small_ScaledFunctions, MultiplyWhatTheStandardLibraryReturns)
{
    EXPECT_DOUBLE_EQ(DeviceMath::ScaledExp{}(1.5, -3.0, 2), std::exp(1.5) * -12);
    EXPECT_DOUBLE_EQ(DeviceMath::ScaledCosh{}(-1.5, 3.0), std::cosh(1.5) * 3);
    EXPECT_DOUBLE_EQ(DeviceMath::ScaledSinh{}(-1.5, 3.0), std::sinh(1.5) * -3);
}

TEST(Small_ScaledFunctions, AProductIsFiniteWhereTheExponentialIsNot)
{
    const double expected = half_of_the_large_exponential();
    const double bound = expected * 1e-12;
    EXPECT_NEAR(DeviceMath::ScaledExp{}(K_LARGE, 1.0, -1), expected, bound);
    const double next = expected / 4 * std::exp(1.0);
    EXPECT_NEAR(DeviceMath::ScaledCosh{}(-K_LARGE - 1, 0.25), next, bound);
    EXPECT_NEAR(DeviceMath::ScaledSinh{}(-K_LARGE - 1, 0.25), -next, bound);
}

TEST(Small_ScaledFunctions, OnlyTheWholeProductOverflowsOrVanishes)
{
    const DeviceMath::ScaledExp scaled_exp;
    EXPECT_NEAR(scaled_exp(709.0, 4.0, -10) / std::exp(700.0), std::exp(9.0) / 256, 1e-9);
    EXPECT_NEAR(scaled_exp(-750.0, 1.0, 100) / std::exp(-680.0),
                std::exp(-70 + 100 * std::log(2.0)), 1e-10);
    EXPECT_NEAR(scaled_exp(180.0F, 1e-41F, 0) / 1e37F, std::exp(180.0) * double(1e-41F) / 1e37,
                1e-6);
}

TEST(Small_ScaledFunctions, NoNumberStaysNoNumber)
{
    const double none = std::numeric_limits<double>::quiet_NaN();
    EXPECT_TRUE(std::isnan(DeviceMath::ScaledExp{}(none, 1.0, 0)));
    EXPECT_TRUE(std::isnan(DeviceMath::ScaledCosh{}(none, 1.0)));
}

TEST(Small_ScaledFunctions, AFactorOfZeroGivesZero)
{
    const double infinity = std::numeric_limits<double>::infinity();
    EXPECT_EQ(DeviceMath::ScaledExp{}(infinity, 0.0, 0), 0);
    EXPECT_EQ(DeviceMath::ScaledCosh{}(infinity, 0.0), 0);
    EXPECT_EQ(DeviceMath::ScaledSinh{}(-infinity, 0.0), 0);
}

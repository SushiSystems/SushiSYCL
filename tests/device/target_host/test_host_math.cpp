/**************************************************************************/
/* test_host_math.cpp                                                     */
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
 * @file test_host_math.cpp
 * @brief Tests the math the host adds to that of the standard library.
 * @author Mustafa Garip
 * @see tests/device/target_host/README.md
 */

#include <SushiSYCL/target_host/host_math.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

using SushiSYCL::TargetHost::HostMath;

namespace
{
    constexpr double K_PI = 3.14159265358979323846;
}

TEST(Small_HostMath, SinpiIsExactAtEveryQuarterTurn)
{
    EXPECT_EQ(HostMath::sinpi(0.5F), 1.0F);
    EXPECT_EQ(HostMath::sinpi(1.0F), 0.0F);
    EXPECT_EQ(HostMath::sinpi(1.5F), -1.0F);
    EXPECT_EQ(HostMath::sinpi(-0.5), -1.0);
    EXPECT_EQ(HostMath::sinpi(1e300), 0.0);
}

TEST(Small_HostMath, SinpiOfAWholeNumberHasTheSignOfTheNumber)
{
    EXPECT_FALSE(std::signbit(HostMath::sinpi(1.0F)));
    EXPECT_TRUE(std::signbit(HostMath::sinpi(-1.0F)));
    EXPECT_TRUE(std::signbit(HostMath::sinpi(-0.0F)));
}

TEST(Small_HostMath, CospiIsExactAtEveryQuarterTurn)
{
    EXPECT_EQ(HostMath::cospi(0.0F), 1.0F);
    EXPECT_EQ(HostMath::cospi(0.5F), 0.0F);
    EXPECT_FALSE(std::signbit(HostMath::cospi(1.5F)));
    EXPECT_EQ(HostMath::cospi(-1.0F), -1.0F);
    EXPECT_EQ(HostMath::cospi(3e300), 1.0);
}

TEST(Small_HostMath, AnglesInHalfTurnsAgreeWithRadians)
{
    EXPECT_FLOAT_EQ(HostMath::sinpi(0.2F), static_cast<float>(std::sin(K_PI * 0.2)));
    EXPECT_FLOAT_EQ(HostMath::sinpi(1.3F), static_cast<float>(std::sin(K_PI * 1.3)));
    EXPECT_FLOAT_EQ(HostMath::cospi(-0.7F), static_cast<float>(std::cos(K_PI * 0.7)));
    EXPECT_DOUBLE_EQ(HostMath::cospi(0.125), std::cos(K_PI / 8));
}

TEST(Small_HostMath, AnAngleThatIsNotFiniteHasNoSine)
{
    EXPECT_TRUE(std::isnan(HostMath::sinpi(std::numeric_limits<float>::infinity())));
    EXPECT_TRUE(std::isnan(HostMath::cospi(std::numeric_limits<double>::quiet_NaN())));
}

TEST(Small_HostMath, RaisesToWholePowers)
{
    EXPECT_FLOAT_EQ(HostMath::exp10(3.0F), 1000.0F);
    EXPECT_FLOAT_EQ(HostMath::exp10(-2.0F), 0.01F);
    EXPECT_EQ(HostMath::pown(-2.0F, 3), -8.0F);
    EXPECT_EQ(HostMath::pown(-1.0F, 16777217), -1.0F);
    EXPECT_EQ(HostMath::pown(2.0, -2), 0.25);
}

TEST(Small_HostMath, SincosReturnsBoth)
{
    double cosine = 0;
    EXPECT_DOUBLE_EQ(HostMath::sincos(0.75, cosine), std::sin(0.75));
    EXPECT_DOUBLE_EQ(cosine, std::cos(0.75));
}

TEST(Small_HostMath, RsqrtIsTheInverseOfTheRoot)
{
    EXPECT_EQ(HostMath::rsqrt(16.0F), 0.25F);
    EXPECT_EQ(HostMath::rsqrt(0.0), std::numeric_limits<double>::infinity());
}

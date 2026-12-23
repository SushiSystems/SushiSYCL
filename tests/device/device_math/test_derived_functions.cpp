/**************************************************************************/
/* test_derived_functions.cpp                                             */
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
 * @file test_derived_functions.cpp
 * @brief Tests the functions computed from those of the target.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/derived_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/half.hpp>

namespace DeviceMath = SushiSYCL::DeviceMath;
using DeviceMath::Half;
using FloatLimits = std::numeric_limits<float>;

TEST(Small_DerivedFunctions, GiveAnglesInHalfTurns)
{
    EXPECT_FLOAT_EQ(DeviceMath::Acospi{}(0.0F), 0.5F);
    EXPECT_FLOAT_EQ(DeviceMath::Asinpi{}(-1.0F), -0.5F);
    EXPECT_DOUBLE_EQ(DeviceMath::Atanpi{}(1.0), 0.25);
    EXPECT_DOUBLE_EQ(DeviceMath::Atan2pi{}(1.0, -1.0), 0.75);
    EXPECT_FLOAT_EQ(DeviceMath::Tanpi{}(0.25F), 1.0F);
    EXPECT_EQ(DeviceMath::Acospi{}(Half(-1)), Half(1));
}

TEST(Small_DerivedFunctions, FdimIsNeverNegative)
{
    EXPECT_EQ(DeviceMath::Fdim{}(5.0F, 3.0F), 2.0F);
    EXPECT_EQ(DeviceMath::Fdim{}(3.0F, 5.0F), 0.0F);
    EXPECT_EQ(DeviceMath::Fdim{}(FloatLimits::infinity(), FloatLimits::infinity()), 0.0F);
    EXPECT_TRUE(std::isnan(DeviceMath::Fdim{}(FloatLimits::quiet_NaN(), 1.0F)));
}

TEST(Small_DerivedFunctions, CompareMagnitudesAndThenNumbers)
{
    EXPECT_EQ(DeviceMath::Maxmag{}(-3.0F, 2.0F), -3.0F);
    EXPECT_EQ(DeviceMath::Maxmag{}(2.0F, -3.0F), -3.0F);
    EXPECT_EQ(DeviceMath::Maxmag{}(-3.0F, 3.0F), 3.0F);
    EXPECT_EQ(DeviceMath::Minmag{}(-3.0F, 2.0F), 2.0F);
    EXPECT_EQ(DeviceMath::Minmag{}(2.0F, -3.0F), 2.0F);
    EXPECT_EQ(DeviceMath::Minmag{}(-3.0F, 3.0F), -3.0F);
    EXPECT_EQ(DeviceMath::Maxmag{}(FloatLimits::quiet_NaN(), 1.0F), 1.0F);
}

TEST(Small_DerivedFunctions, PowrRaisesOnlyNumbersThatAreNotNegative)
{
    EXPECT_FLOAT_EQ(DeviceMath::Powr{}(2.0F, 3.0F), 8.0F);
    EXPECT_FALSE(std::signbit(DeviceMath::Powr{}(-0.0F, 3.0F)));
    EXPECT_EQ(DeviceMath::Powr{}(0.0F, -1.0F), FloatLimits::infinity());
    EXPECT_TRUE(std::isnan(DeviceMath::Powr{}(-1.0F, 2.0F)));
    EXPECT_TRUE(std::isnan(DeviceMath::Powr{}(0.0F, 0.0F)));
    EXPECT_TRUE(std::isnan(DeviceMath::Powr{}(FloatLimits::infinity(), 0.0F)));
    EXPECT_TRUE(std::isnan(DeviceMath::Powr{}(1.0F, FloatLimits::infinity())));
    EXPECT_TRUE(std::isnan(DeviceMath::Powr{}(FloatLimits::quiet_NaN(), 0.0F)));
}

TEST(Small_DerivedFunctions, RootnFindsTheRootOfEveryDegree)
{
    EXPECT_FLOAT_EQ(DeviceMath::Rootn{}(27.0F, 3), 3.0F);
    EXPECT_FLOAT_EQ(DeviceMath::Rootn{}(-27.0F, 3), -3.0F);
    EXPECT_FLOAT_EQ(DeviceMath::Rootn{}(16.0F, -4), 0.5F);
    EXPECT_DOUBLE_EQ(DeviceMath::Rootn{}(1e300, 100), 1000.0);
    EXPECT_EQ(DeviceMath::Rootn{}(Half(32), 5), Half(2));
    EXPECT_EQ(DeviceMath::Rootn{}(0.0F, 3), 0.0F);
    EXPECT_EQ(DeviceMath::Rootn{}(-0.0F, -3), -FloatLimits::infinity());
    EXPECT_EQ(DeviceMath::Rootn{}(FloatLimits::infinity(), 2), FloatLimits::infinity());
}

TEST(Small_DerivedFunctions, RootnHasNoAnswerForAnEvenRootOfANegativeNumber)
{
    EXPECT_TRUE(std::isnan(DeviceMath::Rootn{}(-4.0F, 2)));
    EXPECT_TRUE(std::isnan(DeviceMath::Rootn{}(4.0F, 0)));
}

static_assert(DeviceMath::Mad{}(2.0F, 3.0F, 4.0F) == 10.0F);
static_assert(DeviceMath::Mad{}(Half(200), Half(400), Half(-60000)) == Half(20000));
static_assert(DeviceMath::Divide{}(1.0, 4.0) == 0.25);
static_assert(DeviceMath::Recip{}(Half(8)) == Half(0.125F));

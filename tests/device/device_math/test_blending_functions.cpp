/**************************************************************************/
/* test_blending_functions.cpp                                            */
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
 * @file test_blending_functions.cpp
 * @brief Tests the functions that blend numbers and turn degrees.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/blending_functions.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/half.hpp>

namespace DeviceMath = SushiSYCL::DeviceMath;
using DeviceMath::Half;

TEST(Small_BlendingFunctions, TurnRadiansIntoDegreesAndBack)
{
    constexpr double K_PI = 3.14159265358979323846;
    EXPECT_DOUBLE_EQ(DeviceMath::Degrees{}(K_PI), 180.0);
    EXPECT_DOUBLE_EQ(DeviceMath::Radians{}(180.0), K_PI);
    EXPECT_FLOAT_EQ(DeviceMath::Degrees{}(1.0F), 57.29578F);
    EXPECT_FLOAT_EQ(DeviceMath::Radians{}(1.0F), 0.017453292F);
}

static_assert(DeviceMath::Mix{}(1.0F, 3.0F, 0.0F) == 1.0F);
static_assert(DeviceMath::Mix{}(1.0F, 3.0F, 0.25F) == 1.5F);
static_assert(DeviceMath::Mix{}(Half(1), Half(3), Half(1)) == Half(3));

static_assert(DeviceMath::Step{}(2.0F, 1.0F) == 0.0F);
static_assert(DeviceMath::Step{}(2.0F, 2.0F) == 1.0F);

static_assert(DeviceMath::Smoothstep{}(1.0, 3.0, 0.0) == 0.0);
static_assert(DeviceMath::Smoothstep{}(1.0, 3.0, 1.5) == 0.15625);
static_assert(DeviceMath::Smoothstep{}(1.0, 3.0, 2.0) == 0.5);
static_assert(DeviceMath::Smoothstep{}(1.0, 3.0, 9.0) == 1.0);

static_assert(DeviceMath::Sign{}(-7.0F) == -1.0F);
static_assert(DeviceMath::Sign{}(Half(0.5F)) == Half(1));
static_assert(DeviceMath::SignBit{}(DeviceMath::Sign{}(-0.0F)));
static_assert(DeviceMath::bits_of(DeviceMath::Sign{}(DeviceMath::QuietNan<float>{}(0))) == 0);

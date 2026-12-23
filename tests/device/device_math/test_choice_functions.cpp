/**************************************************************************/
/* test_choice_functions.cpp                                              */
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
 * @file test_choice_functions.cpp
 * @brief Tests the functions that choose between two values.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/choice_functions.hpp>

#include <gtest/gtest.h>

#include <limits>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/half.hpp>

namespace DeviceMath = SushiSYCL::DeviceMath;
using DeviceMath::Half;
using FloatLimits = std::numeric_limits<float>;

TEST(Small_Clamp, KeepsANumberBetweenTwoOthers)
{
    EXPECT_EQ(DeviceMath::Clamp{}(5.0F, 1.0F, 3.0F), 3.0F);
    EXPECT_EQ(DeviceMath::Clamp{}(-5.0, 1.0, 3.0), 1.0);
    EXPECT_EQ(DeviceMath::Clamp{}(Half(2), Half(1), Half(3)), Half(2));
    EXPECT_EQ(DeviceMath::Clamp{}(FloatLimits::quiet_NaN(), 1.0F, 3.0F), 1.0F);
}

static_assert(DeviceMath::Clamp{}(5, 1, 3) == 3 && DeviceMath::Clamp{}(0U, 1U, 3U) == 1U);

static_assert(DeviceMath::Max{}(2, 3) == 3 && DeviceMath::Min{}(2, 3) == 2);
static_assert(DeviceMath::Max{}(-1.0F, -2.0F) == -1.0F);
static_assert(DeviceMath::Min{}(Half(1), Half(-1)) == Half(-1));
static_assert(DeviceMath::SignBit{}(DeviceMath::Max{}(-0.0F, 0.0F)));
static_assert(!DeviceMath::SignBit{}(DeviceMath::Min{}(0.0F, -0.0F)));

static_assert(DeviceMath::Bitselect{}(0b1100, 0b1010, 0b0110) == 0b1010);
static_assert(DeviceMath::Bitselect{}(1.0F, -2.0F, -0.0F) == -1.0F);

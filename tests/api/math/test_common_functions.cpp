/**************************************************************************/
/* test_common_functions.cpp                                              */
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
 * @file test_common_functions.cpp
 * @brief Tests the common functions for one number and for several.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/common_functions.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/marray_aliases.hpp>
#include <SushiSYCL/vector_types/vec_aliases.hpp>

using sycl::half;

TEST(Small_CommonFunctions, FindTheLargerAndTheSmaller)
{
    const sycl::int2 numbers(1, 5);
    EXPECT_EQ(sycl::max(2, 3), 3);
    EXPECT_EQ(sycl::min(2.0F, 3.0F), 2.0F);
    EXPECT_EQ(sycl::max(numbers, sycl::int2(3))[0], 3);
    EXPECT_EQ(sycl::max(numbers, 3)[1], 5);
    EXPECT_EQ(sycl::min(numbers, 3)[1], 3);
    EXPECT_EQ(sycl::min(sycl::mhalf2(half(1), half(2)), sycl::mhalf2(half(3), half(0)))[1],
              half(0));
}

TEST(Small_CommonFunctions, ClampKeepsNumbersBetweenTwoOthers)
{
    const sycl::float2 numbers(-1.0F, 5.0F);
    EXPECT_EQ(sycl::clamp(7, 1, 3), 3);
    EXPECT_EQ(sycl::clamp(numbers, 0.0F, 3.0F)[0], 0.0F);
    EXPECT_EQ(sycl::clamp(numbers, 0.0F, 3.0F)[1], 3.0F);
    EXPECT_EQ(sycl::clamp(numbers, sycl::float2(-2.0F), sycl::float2(9.0F, 4.0F))[1], 4.0F);
}

TEST(Small_CommonFunctions, BlendNumbers)
{
    const sycl::float2 low(1.0F, 10.0F);
    const sycl::float2 high(3.0F, 20.0F);
    EXPECT_EQ(sycl::mix(1.0, 3.0, 0.25), 1.5);
    EXPECT_EQ(sycl::mix(low, high, 0.5F)[1], 15.0F);
    EXPECT_EQ(sycl::mix(low, high, sycl::float2(0.0F, 1.0F))[1], 20.0F);
    EXPECT_EQ(sycl::step(2.0F, 1.0F), 0.0F);
    EXPECT_EQ(sycl::step(low, high)[0], 1.0F);
    EXPECT_EQ(sycl::step(2.0F, low)[1], 1.0F);
    EXPECT_EQ(sycl::smoothstep(1.0, 3.0, 1.5), 0.15625);
    EXPECT_EQ(sycl::smoothstep(1.0F, 3.0F, sycl::float2(2.0F, 9.0F))[0], 0.5F);
    EXPECT_EQ(sycl::smoothstep(low, high, high)[1], 1.0F);
}

TEST(Small_CommonFunctions, TurnAnglesAndFindSigns)
{
    EXPECT_FLOAT_EQ(sycl::degrees(1.0F), 57.29578F);
    EXPECT_DOUBLE_EQ(sycl::radians(sycl::mdouble2(180.0))[1], 3.14159265358979323846);
    EXPECT_EQ(sycl::sign(half(-3)), half(-1));
    EXPECT_EQ(sycl::sign(sycl::float2(0.0F, 4.0F))[1], 1.0F);
}

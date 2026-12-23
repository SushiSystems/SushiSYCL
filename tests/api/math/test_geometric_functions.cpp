/**************************************************************************/
/* test_geometric_functions.cpp                                           */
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
 * @file test_geometric_functions.cpp
 * @brief Tests the geometric functions for vectors, math arrays and one number.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/geometric_functions.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/marray_aliases.hpp>
#include <SushiSYCL/vector_types/vec_aliases.hpp>

using sycl::half;

TEST(Small_GeometricFunctions, CrossIsAtRightAnglesToBoth)
{
    const sycl::float3 product =
        sycl::cross(sycl::float3(1.0F, 2.0F, 3.0F), sycl::float3(4.0F, 5.0F, 7.0F));
    EXPECT_EQ(product[0], -1.0F);
    EXPECT_EQ(product[1], 5.0F);
    EXPECT_EQ(product[2], -3.0F);
    const sycl::mdouble4 four =
        sycl::cross(sycl::mdouble4(1.0, 0.0, 0.0, 9.0), sycl::mdouble4(0.0, 1.0, 0.0, 9.0));
    EXPECT_EQ(four[2], 1.0);
    EXPECT_EQ(four[3], 0.0);
}

TEST(Small_GeometricFunctions, DotAddsTheProductsOfEachPlace)
{
    const sycl::float4 numbers(1.0F, 2.0F, 3.0F, 4.0F);
    EXPECT_EQ(sycl::dot(numbers, numbers), 30.0F);
    EXPECT_EQ(sycl::dot(numbers.lo(), numbers.hi()), 11.0F);
    EXPECT_EQ(sycl::dot(sycl::mhalf2(half(2), half(3)), sycl::mhalf2(half(4), half(5))), half(23));
    EXPECT_EQ(sycl::dot(2.0, 3.0), 6.0);
}

TEST(Small_GeometricFunctions, MeasureLengthsAndDistances)
{
    const sycl::double2 from(1.0, 1.0);
    const sycl::double2 to(4.0, 5.0);
    EXPECT_EQ(sycl::length(sycl::float2(3.0F, 4.0F)), 5.0F);
    EXPECT_EQ(sycl::length(-2.0F), 2.0F);
    EXPECT_EQ(sycl::distance(from, to), 5.0);
    EXPECT_EQ(sycl::distance(half(1), half(3)), half(2));
    EXPECT_EQ(sycl::fast_length(sycl::float2(3.0F, 4.0F)), 5.0F);
    EXPECT_EQ(sycl::fast_distance(sycl::mfloat2(1.0F), sycl::mfloat2(4.0F, 5.0F)), 5.0F);
}

TEST(Small_GeometricFunctions, NormalizeKeepsTheDirection)
{
    EXPECT_FLOAT_EQ(sycl::normalize(sycl::float2(3.0F, 4.0F))[1], 0.8F);
    EXPECT_EQ(sycl::normalize(sycl::float2(0.0F))[0], 0.0F);
    EXPECT_EQ(sycl::normalize(-5.0), -1.0);
    EXPECT_FLOAT_EQ(sycl::fast_normalize(sycl::mfloat2(3.0F, 4.0F))[0], 0.6F);
    EXPECT_EQ(sycl::fast_normalize(sycl::float3(0.0F))[2], 0.0F);
}

/**************************************************************************/
/* test_vector_length.cpp                                                 */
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
 * @file test_vector_length.cpp
 * @brief Tests the length of a vector whose squares do not fit its type.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/vector_length.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include <SushiSYCL/vector_types/vec_aliases.hpp>

using SushiSYCL::Api::VectorLength;

TEST(Small_VectorLength, MeasuresNumbersWhoseSquaresFit)
{
    const sycl::float2 sides(3.0F, -4.0F);
    EXPECT_EQ(VectorLength<sycl::float2>(sides).value(), 5.0F);
    EXPECT_FLOAT_EQ(VectorLength<sycl::float2>(sides).direction()[1], -0.8F);
}

TEST(Small_VectorLength, MeasuresNumbersWhoseSquaresDoNotFit)
{
    const sycl::float2 large(3e30F, 4e30F);
    const sycl::double3 small(3e-200, 0.0, 4e-200);
    const sycl::float2 smallest(std::numeric_limits<float>::denorm_min(), 0.0F);
    EXPECT_FLOAT_EQ(VectorLength<sycl::float2>(large).value(), 5e30F);
    EXPECT_FLOAT_EQ(VectorLength<sycl::float2>(large).direction()[0], 0.6F);
    EXPECT_DOUBLE_EQ(VectorLength<sycl::double3>(small).value(), 5e-200);
    EXPECT_DOUBLE_EQ(VectorLength<sycl::double3>(small).direction()[2], 0.8);
    EXPECT_EQ(VectorLength<sycl::float2>(smallest).value(),
              std::numeric_limits<float>::denorm_min());
    EXPECT_EQ(VectorLength<sycl::float2>(smallest).direction()[0], 1.0F);
}

TEST(Small_VectorLength, LeavesAVectorWithoutLength)
{
    const sycl::float3 nothing(0.0F);
    EXPECT_EQ(VectorLength<sycl::float3>(nothing).value(), 0.0F);
    EXPECT_EQ(VectorLength<sycl::float3>(nothing).direction()[1], 0.0F);
}

TEST(Small_VectorLength, IsInfiniteOrNoNumberWithSuchANumber)
{
    const sycl::float2 infinite(std::numeric_limits<float>::infinity(), 1.0F);
    const sycl::float2 unknown(std::numeric_limits<float>::quiet_NaN(), 1e30F);
    EXPECT_EQ(VectorLength<sycl::float2>(infinite).value(), std::numeric_limits<float>::infinity());
    EXPECT_TRUE(std::isnan(VectorLength<sycl::float2>(unknown).value()));
}

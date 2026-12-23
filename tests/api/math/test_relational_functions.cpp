/**************************************************************************/
/* test_relational_functions.cpp                                          */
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
 * @file test_relational_functions.cpp
 * @brief Tests the questions about numbers and the choices they lead to.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/relational_functions.hpp>

#include <gtest/gtest.h>

#include <limits>
#include <type_traits>

#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/marray_aliases.hpp>
#include <SushiSYCL/vector_types/vec_aliases.hpp>

using sycl::half;
using FloatLimits = std::numeric_limits<float>;

namespace
{
    /// @brief Checks the answers of a question for 1 and 2, for 2 and 2, and for a NaN and 2.
    void expect_answers(const char* name, const sycl::int3& answers, bool below, bool equal,
                        bool unordered)
    {
        SCOPED_TRACE(name);
        EXPECT_EQ(answers[0], below ? -1 : 0);
        EXPECT_EQ(answers[1], equal ? -1 : 0);
        EXPECT_EQ(answers[2], unordered ? -1 : 0);
    }
} // namespace

TEST(Small_RelationalFunctions, CompareTheNumbersOfEachPlace)
{
    const sycl::float3 left(1.0F, 2.0F, FloatLimits::quiet_NaN());
    const sycl::float3 right(2.0F);
    expect_answers("isequal", sycl::isequal(left, right), false, true, false);
    expect_answers("isnotequal", sycl::isnotequal(left, right), true, false, true);
    expect_answers("isgreater", sycl::isgreater(right, left), true, false, false);
    expect_answers("isgreaterequal", sycl::isgreaterequal(right, left), true, true, false);
    expect_answers("isless", sycl::isless(left, right), true, false, false);
    expect_answers("islessequal", sycl::islessequal(left, right), true, true, false);
    expect_answers("islessgreater", sycl::islessgreater(left, right), true, false, false);
    expect_answers("isordered", sycl::isordered(left, right), true, true, false);
    expect_answers("isunordered", sycl::isunordered(left, right), false, false, true);
}

TEST(Small_RelationalFunctions, ClassifyTheNumbersOfEachPlace)
{
    const sycl::float4 numbers(-1.0F, FloatLimits::infinity(), FloatLimits::quiet_NaN(),
                               FloatLimits::denorm_min());
    EXPECT_EQ(sycl::isfinite(numbers)[0], -1);
    EXPECT_EQ(sycl::isfinite(numbers)[1], 0);
    EXPECT_EQ(sycl::isinf(numbers)[1], -1);
    EXPECT_EQ(sycl::isnan(numbers)[2], -1);
    EXPECT_EQ(sycl::isnormal(numbers)[0], -1);
    EXPECT_EQ(sycl::isnormal(numbers)[3], 0);
    EXPECT_EQ(sycl::signbit(numbers)[0], -1);
    EXPECT_EQ(sycl::signbit(numbers)[3], 0);
}

TEST(Small_RelationalFunctions, AnswerForOneNumberAndForAMathArrayWithBool)
{
    static_assert(std::is_same_v<decltype(sycl::isless(1.0F, 2.0F)), bool>);
    static_assert(
        std::is_same_v<decltype(sycl::isnan(sycl::mdouble2(0.0))), sycl::marray<bool, 2>>);
    static_assert(std::is_same_v<decltype(sycl::isnan(sycl::double2(0.0))), sycl::long2>);
    EXPECT_TRUE(sycl::isless(half(1), half(2)));
    EXPECT_FALSE(sycl::isequal(1.0, 2.0));
    EXPECT_TRUE(sycl::signbit(-0.0));
    EXPECT_TRUE(sycl::isgreater(sycl::mfloat2(1.0F, 3.0F), sycl::mfloat2(2.0F))[1]);
}

TEST(Small_RelationalFunctions, AnyAndAllReadTheFirstBitOfAVector)
{
    static_assert(std::is_same_v<decltype(sycl::any(sycl::int2(0))), int>);
    static_assert(std::is_same_v<decltype(sycl::any(sycl::marray<bool, 2>(false))), bool>);
    EXPECT_EQ(sycl::any(sycl::int2(1, -1)), 1);
    EXPECT_EQ(sycl::any(sycl::int2(1, 1)), 0);
    EXPECT_EQ(sycl::all(sycl::int2(-1, -5)), 1);
    EXPECT_EQ(sycl::all(sycl::int2(-1, 1)), 0);
    EXPECT_TRUE(sycl::any(sycl::marray<bool, 2>(false, true)));
    EXPECT_FALSE(sycl::all(sycl::marray<bool, 2>(false, true)));
}

TEST(Small_RelationalFunctions, SelectTakesTheSecondValueWhereTheChoiceIsTrue)
{
    const sycl::float2 refused(1.0F, 2.0F);
    const sycl::float2 chosen(3.0F, 4.0F);
    const sycl::float2 mixed = sycl::select(refused, chosen, chosen > 3.0F);
    EXPECT_EQ(mixed[0], 1.0F);
    EXPECT_EQ(mixed[1], 4.0F);
    EXPECT_EQ(sycl::select(refused, chosen, sycl::uint2(0x80000000U, 1U))[0], 3.0F);
    EXPECT_EQ(sycl::select(refused, chosen, sycl::uint2(0x80000000U, 1U))[1], 2.0F);
    EXPECT_EQ(sycl::select(1, 2, true), 2);
    EXPECT_EQ(sycl::select(sycl::mint2(1), sycl::mint2(2), sycl::marray<bool, 2>(true, false))[0],
              2);
}

TEST(Small_RelationalFunctions, BitselectTakesEachBitFromOneOfTwo)
{
    EXPECT_EQ(sycl::bitselect(0b1100, 0b1010, 0b0110), 0b1010);
    EXPECT_EQ(sycl::bitselect(sycl::float2(1.0F), sycl::float2(-2.0F), sycl::float2(-0.0F))[1],
              -1.0F);
}

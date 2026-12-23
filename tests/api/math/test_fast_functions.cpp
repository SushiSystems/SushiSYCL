/**************************************************************************/
/* test_fast_functions.cpp                                                */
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
 * @file test_fast_functions.cpp
 * @brief Tests the functions whose accuracy the device chooses.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/fast_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>

#include <SushiSYCL/vector_types/vec_aliases.hpp>

namespace
{
    /// @brief Checks the results of one function, for one number and for two.
    void expect_both(const char* name, float expected, float one, sycl::float2 two)
    {
        SCOPED_TRACE(name);
        EXPECT_FLOAT_EQ(one, expected);
        EXPECT_FLOAT_EQ(two[1], expected);
    }
} // namespace

TEST(Small_FastFunctions, OfOneNumberAgreeWithTheStandardLibrary)
{
    const float x = 0.375F;
    const sycl::float2 both(x);
    expect_both("cos", std::cos(x), sycl::native::cos(x), sycl::native::cos(both));
    expect_both("exp", std::exp(x), sycl::native::exp(x), sycl::native::exp(both));
    expect_both("exp10", std::pow(10.0F, x), sycl::native::exp10(x), sycl::native::exp10(both));
    expect_both("exp2", std::exp2(x), sycl::native::exp2(x), sycl::native::exp2(both));
    expect_both("log", std::log(x), sycl::native::log(x), sycl::native::log(both));
    expect_both("log10", std::log10(x), sycl::native::log10(x), sycl::native::log10(both));
    expect_both("log2", std::log2(x), sycl::native::log2(x), sycl::native::log2(both));
    expect_both("recip", 1 / x, sycl::native::recip(x), sycl::native::recip(both));
    expect_both("rsqrt", 1 / std::sqrt(x), sycl::native::rsqrt(x), sycl::native::rsqrt(both));
    expect_both("sin", std::sin(x), sycl::native::sin(x), sycl::native::sin(both));
    expect_both("sqrt", std::sqrt(x), sycl::native::sqrt(x), sycl::native::sqrt(both));
    expect_both("tan", std::tan(x), sycl::native::tan(x), sycl::native::tan(both));
}

TEST(Small_FastFunctions, OfTwoNumbersAgreeWithTheStandardLibrary)
{
    const sycl::float2 sixes(6.0F);
    const sycl::float2 twos(2.0F);
    expect_both("divide", 3.0F, sycl::native::divide(6.0F, 2.0F),
                sycl::native::divide(sixes, twos));
    expect_both("powr", 36.0F, sycl::native::powr(6.0F, 2.0F), sycl::native::powr(sixes, twos));
}

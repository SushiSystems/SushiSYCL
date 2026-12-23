/**************************************************************************/
/* test_target_functions.cpp                                              */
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
 * @file test_target_functions.cpp
 * @brief Tests that each function reaches its own primitive of the target.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/target_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <type_traits>

#include <SushiSYCL/device_math/half.hpp>

namespace DeviceMath = SushiSYCL::DeviceMath;
using DeviceMath::Half;

namespace
{
    /// @brief Runs each test with every number a kernel computes with.
    template <typename Number>
    class Small_TargetFunctions : public ::testing::Test
    {
        protected:
            /// @brief Is the relative error of a few roundings.
            static constexpr double K_TOLERANCE = std::is_same_v<Number, double>  ? 1e-15
                                                  : std::is_same_v<Number, float> ? 5e-7
                                                                                  : 1e-3;

            /// @brief Checks that @p result is @p expected but for a few roundings.
            static void expect_near(Number result, double expected)
            {
                EXPECT_NEAR(static_cast<double>(result), expected,
                            K_TOLERANCE * std::fabs(expected));
            }
    };

    using KernelNumbers = ::testing::Types<float, double, Half>;
} // namespace

TYPED_TEST_SUITE(Small_TargetFunctions, KernelNumbers);

TYPED_TEST(Small_TargetFunctions, AgreeWithTheStandardLibrary)
{
    using Number = TypeParam;
    const auto expect_near = [](Number result, double expected)
    {
        TestFixture::expect_near(result, expected);
    };
    expect_near(DeviceMath::Acos{}(Number(0.375)), std::acos(0.375));
    expect_near(DeviceMath::Acosh{}(Number(1.5)), std::acosh(1.5));
    expect_near(DeviceMath::Asin{}(Number(0.375)), std::asin(0.375));
    expect_near(DeviceMath::Asinh{}(Number(0.375)), std::asinh(0.375));
    expect_near(DeviceMath::Atan{}(Number(0.375)), std::atan(0.375));
    expect_near(DeviceMath::Atanh{}(Number(0.375)), std::atanh(0.375));
    expect_near(DeviceMath::Cbrt{}(Number(2.5)), std::cbrt(2.5));
    expect_near(DeviceMath::Ceil{}(Number(2.5)), std::ceil(2.5));
    expect_near(DeviceMath::Cos{}(Number(0.375)), std::cos(0.375));
    expect_near(DeviceMath::Cosh{}(Number(0.375)), std::cosh(0.375));
    expect_near(DeviceMath::Erf{}(Number(0.375)), std::erf(0.375));
    expect_near(DeviceMath::Erfc{}(Number(0.375)), std::erfc(0.375));
    expect_near(DeviceMath::Exp{}(Number(0.375)), std::exp(0.375));
    expect_near(DeviceMath::Exp2{}(Number(0.375)), std::exp2(0.375));
    expect_near(DeviceMath::Expm1{}(Number(0.375)), std::expm1(0.375));
    expect_near(DeviceMath::Fabs{}(Number(-2.5)), std::fabs(-2.5));
    expect_near(DeviceMath::Floor{}(Number(2.5)), std::floor(2.5));
    expect_near(DeviceMath::Lgamma{}(Number(2.5)), std::lgamma(2.5));
    expect_near(DeviceMath::Log{}(Number(0.375)), std::log(0.375));
    expect_near(DeviceMath::Log10{}(Number(0.375)), std::log10(0.375));
    expect_near(DeviceMath::Log1p{}(Number(0.375)), std::log1p(0.375));
    expect_near(DeviceMath::Log2{}(Number(0.375)), std::log2(0.375));
    expect_near(DeviceMath::Rint{}(Number(2.5)), std::rint(2.5));
    expect_near(DeviceMath::Round{}(Number(2.5)), std::round(2.5));
    expect_near(DeviceMath::Sin{}(Number(0.375)), std::sin(0.375));
    expect_near(DeviceMath::Sinh{}(Number(0.375)), std::sinh(0.375));
    expect_near(DeviceMath::Sqrt{}(Number(0.375)), std::sqrt(0.375));
    expect_near(DeviceMath::Tan{}(Number(0.375)), std::tan(0.375));
    expect_near(DeviceMath::Tanh{}(Number(0.375)), std::tanh(0.375));
    expect_near(DeviceMath::Tgamma{}(Number(0.375)), std::tgamma(0.375));
    expect_near(DeviceMath::Trunc{}(Number(-2.5)), std::trunc(-2.5));
    expect_near(DeviceMath::Atan2{}(Number(1.5), Number(-0.5)), std::atan2(1.5, -0.5));
    expect_near(DeviceMath::Copysign{}(Number(1.5), Number(-0.5)), std::copysign(1.5, -0.5));
    expect_near(DeviceMath::Fmax{}(Number(1.5), Number(-0.5)), std::fmax(1.5, -0.5));
    expect_near(DeviceMath::Fmin{}(Number(1.5), Number(-0.5)), std::fmin(1.5, -0.5));
    expect_near(DeviceMath::Fmod{}(Number(5.5), Number(1.5)), std::fmod(5.5, 1.5));
    expect_near(DeviceMath::Hypot{}(Number(1.5), Number(-0.5)), std::hypot(1.5, -0.5));
    expect_near(DeviceMath::Pow{}(Number(1.5), Number(-0.5)), std::pow(1.5, -0.5));
    expect_near(DeviceMath::Remainder{}(Number(5.5), Number(1.5)), std::remainder(5.5, 1.5));
}

TYPED_TEST(Small_TargetFunctions, ComputeWhatTheStandardLibraryLacks)
{
    using Number = TypeParam;
    TestFixture::expect_near(DeviceMath::Exp10{}(Number(2)), 100);
    TestFixture::expect_near(DeviceMath::Pown{}(Number(-3), 3), -27);
    TestFixture::expect_near(DeviceMath::Rsqrt{}(Number(16)), 0.25);
    TestFixture::expect_near(DeviceMath::Sinpi{}(Number(0.5)), 1);
    TestFixture::expect_near(DeviceMath::Cospi{}(Number(1)), -1);
    TestFixture::expect_near(DeviceMath::Ldexp{}(Number(1.5), -2), 0.375);
}

TEST(Small_Fma, RoundsOnce)
{
    // The product is 1 less the square, which one rounding of the product would lose.
    EXPECT_EQ(DeviceMath::Fma{}(1 + 0x1p-13F, 1 - 0x1p-13F, -1.0F), -0x1p-26F);
    EXPECT_EQ(DeviceMath::Fma{}(1 + 0x1p-27, 1 - 0x1p-27, -1.0), -0x1p-54);
    EXPECT_EQ(DeviceMath::Fma{}(Half(1 + 0x1p-6F), Half(1 - 0x1p-6F), Half(-1)), Half(-0x1p-12F));
}

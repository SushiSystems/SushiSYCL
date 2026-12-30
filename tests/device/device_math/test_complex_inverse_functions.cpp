/**************************************************************************/
/* test_complex_inverse_functions.cpp                                     */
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
 * @file test_complex_inverse_functions.cpp
 * @brief Tests the inverse trigonometric and hyperbolic functions of complex numbers.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/complex_inverse_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <complex>

#include "complex_expectations.hpp"

namespace DeviceMath = SushiSYCL::DeviceMath;

namespace
{
    constexpr double K_QUARTER_TURN = 1.5707963267948966;
} // namespace

TEST(Small_ComplexInverseFunctions, AsinGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::asin(z);
    };
    expect_the_hosts<DeviceMath::ComplexAsin, float>(host);
    expect_the_hosts<DeviceMath::ComplexAsin, double>(host);
}

TEST(Small_ComplexInverseFunctions, AcosGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::acos(z);
    };
    expect_the_hosts<DeviceMath::ComplexAcos, float>(host);
    expect_the_hosts<DeviceMath::ComplexAcos, double>(host);
}

TEST(Small_ComplexInverseFunctions, AtanGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::atan(z);
    };
    expect_the_hosts<DeviceMath::ComplexAtan, float>(host);
    expect_the_hosts<DeviceMath::ComplexAtan, double>(host);
}

TEST(Small_ComplexInverseFunctions, AsinhGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::asinh(z);
    };
    expect_the_hosts<DeviceMath::ComplexAsinh, float>(host);
    expect_the_hosts<DeviceMath::ComplexAsinh, double>(host);
}

TEST(Small_ComplexInverseFunctions, AcoshGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::acosh(z);
    };
    expect_the_hosts<DeviceMath::ComplexAcosh, float>(host);
    expect_the_hosts<DeviceMath::ComplexAcosh, double>(host);
}

TEST(Small_ComplexInverseFunctions, AtanhGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::atanh(z);
    };
    expect_the_hosts<DeviceMath::ComplexAtanh, float>(host);
    expect_the_hosts<DeviceMath::ComplexAtanh, double>(host);
}

TEST(Small_ComplexInverseFunctions, HaveAPlaceForNumbersWhoseSquareIsTooLarge)
{
    const double size = std::log(2 * double(3e38F));
    expect_parts(DeviceMath::ComplexAsinh{}(FloatParts{3e38F, 0}), {size, 0});
    expect_parts(DeviceMath::ComplexAcosh{}(FloatParts{3e38F, 0}), {size, 0});
    expect_parts(DeviceMath::ComplexAtan{}(FloatParts{3e38F, 0}), {K_QUARTER_TURN, 0});
}

TEST(Small_ComplexInverseFunctions, AtanhIsInfiniteAtOneAlone)
{
    expect_parts(DeviceMath::ComplexAtanh{}(FloatParts{1, 0}), {K_FLOAT_INFINITY, 0});
    const float tiny = 1e-40F;
    expect_parts(DeviceMath::ComplexAtanh{}(FloatParts{1, tiny}),
                 {std::log(2 / double(tiny)) / 2, K_QUARTER_TURN / 2});
}

TEST(Small_ComplexInverseFunctions, InfiniteNumbersFollowAnnexG)
{
    expect_parts(DeviceMath::ComplexAsinh{}(FloatParts{K_FLOAT_INFINITY, K_FLOAT_INFINITY}),
                 {K_FLOAT_INFINITY, K_QUARTER_TURN / 2});
    expect_parts(DeviceMath::ComplexAcos{}(FloatParts{-K_FLOAT_INFINITY, K_FLOAT_INFINITY}),
                 {K_QUARTER_TURN * 1.5, -K_FLOAT_INFINITY});
    expect_parts(DeviceMath::ComplexAcosh{}(FloatParts{K_FLOAT_NAN, K_FLOAT_INFINITY}),
                 {K_FLOAT_INFINITY, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexAtanh{}(FloatParts{K_FLOAT_INFINITY, K_FLOAT_NAN}),
                 {0, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexAcos{}(FloatParts{0, K_FLOAT_NAN}),
                 {K_QUARTER_TURN, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexAcosh{}(FloatParts{0, K_FLOAT_NAN}),
                 {K_FLOAT_NAN, K_QUARTER_TURN});
}

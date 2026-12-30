/**************************************************************************/
/* test_complex_elementary_functions.cpp                                  */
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
 * @file test_complex_elementary_functions.cpp
 * @brief Tests the exponential, trigonometric and hyperbolic functions of complex numbers.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/complex_elementary_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <complex>

#include "complex_expectations.hpp"

namespace DeviceMath = SushiSYCL::DeviceMath;

TEST(Small_ComplexElementaryFunctions, ExpGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::exp(z);
    };
    expect_the_hosts<DeviceMath::ComplexExp, float>(host);
    expect_the_hosts<DeviceMath::ComplexExp, double>(host);
}

TEST(Small_ComplexElementaryFunctions, LogGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::log(z);
    };
    expect_the_hosts<DeviceMath::ComplexLog, float>(host);
    expect_the_hosts<DeviceMath::ComplexLog, double>(host);
}

TEST(Small_ComplexElementaryFunctions, SqrtGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::sqrt(z);
    };
    expect_the_hosts<DeviceMath::ComplexSqrt, float>(host);
    expect_the_hosts<DeviceMath::ComplexSqrt, double>(host);
}

TEST(Small_ComplexElementaryFunctions, SinhGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::sinh(z);
    };
    expect_the_hosts<DeviceMath::ComplexSinh, float>(host);
    expect_the_hosts<DeviceMath::ComplexSinh, double>(host);
}

TEST(Small_ComplexElementaryFunctions, CoshGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::cosh(z);
    };
    expect_the_hosts<DeviceMath::ComplexCosh, float>(host);
    expect_the_hosts<DeviceMath::ComplexCosh, double>(host);
}

TEST(Small_ComplexElementaryFunctions, TanhGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::tanh(z);
    };
    expect_the_hosts<DeviceMath::ComplexTanh, float>(host);
    expect_the_hosts<DeviceMath::ComplexTanh, double>(host);
}

TEST(Small_ComplexElementaryFunctions, SinGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::sin(z);
    };
    expect_the_hosts<DeviceMath::ComplexSin, float>(host);
    expect_the_hosts<DeviceMath::ComplexSin, double>(host);
}

TEST(Small_ComplexElementaryFunctions, CosGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::cos(z);
    };
    expect_the_hosts<DeviceMath::ComplexCos, float>(host);
    expect_the_hosts<DeviceMath::ComplexCos, double>(host);
}

TEST(Small_ComplexElementaryFunctions, TanGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::tan(z);
    };
    expect_the_hosts<DeviceMath::ComplexTan, float>(host);
    expect_the_hosts<DeviceMath::ComplexTan, double>(host);
}

TEST(Small_ComplexElementaryFunctions, PowGivesWhatTheHostGives)
{
    const auto cube = [](const std::complex<double>& z)
    {
        return std::pow(z, std::complex<double>(1.5, -0.25));
    };
    const DeviceMath::ComplexParts<double> power{1.5, -0.25};
    const DeviceMath::ComplexParts<double> base{-0.875, 2.75};
    expect_parts(DeviceMath::ComplexPow{}(base, power), cube({-0.875, 2.75}));
}

TEST(Small_ComplexElementaryFunctions, LogKeepsItsRealPartNearTheUnitCircle)
{
    const float real = 0.6F;
    const float imaginary = 0.8F;
    const double expected = std::log(std::complex<double>(real, imaginary)).real();
    EXPECT_NEAR(DeviceMath::ComplexLog{}(FloatParts{real, imaginary}).real, expected,
                1e-4 * std::fabs(expected));
}

TEST(Small_ComplexElementaryFunctions, AFactorOfZeroStaysZeroBesideAnInfiniteExponential)
{
    expect_parts(DeviceMath::ComplexExp{}(FloatParts{100, 0}), {K_FLOAT_INFINITY, 0});
    expect_parts(DeviceMath::ComplexSinh{}(FloatParts{-100, 0}), {-K_FLOAT_INFINITY, 0});
    expect_parts(DeviceMath::ComplexCosh{}(FloatParts{K_FLOAT_INFINITY, 0}), {K_FLOAT_INFINITY, 0});
}

TEST(Small_ComplexElementaryFunctions, TanhAndTanEndAtOne)
{
    expect_parts(DeviceMath::ComplexTanh{}(FloatParts{100, 0}), {1, 0});
    expect_parts(DeviceMath::ComplexTanh{}(FloatParts{-K_FLOAT_INFINITY, 1}), {-1, 0});
    expect_parts(DeviceMath::ComplexTan{}(FloatParts{0, 100}), {0, 1});
}

TEST(Small_ComplexElementaryFunctions, SqrtKeepsToItsSideOfTheCut)
{
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{-4, 0.0F}), {0, 2});
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{-4, -0.0F}), {0, -2});
}

TEST(Small_ComplexElementaryFunctions, SqrtHasAPlaceForNumbersOfEverySize)
{
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{2e38F, 0}), {std::sqrt(double(2e38F)), 0});
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{4e-42F, 0}), {std::sqrt(double(4e-42F)), 0});
}

TEST(Small_ComplexElementaryFunctions, InfiniteNumbersFollowAnnexG)
{
    expect_parts(DeviceMath::ComplexExp{}(FloatParts{-K_FLOAT_INFINITY, K_FLOAT_INFINITY}), {0, 0});
    expect_parts(DeviceMath::ComplexExp{}(FloatParts{K_FLOAT_INFINITY, K_FLOAT_NAN}),
                 {K_FLOAT_INFINITY, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexSinh{}(FloatParts{0, K_FLOAT_INFINITY}), {0, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexCosh{}(FloatParts{0, K_FLOAT_INFINITY}), {K_FLOAT_NAN, 0});
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{K_FLOAT_NAN, -K_FLOAT_INFINITY}),
                 {K_FLOAT_INFINITY, -K_FLOAT_INFINITY});
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{-K_FLOAT_INFINITY, 1}),
                 {0, K_FLOAT_INFINITY});
    expect_parts(DeviceMath::ComplexProj{}(FloatParts{K_FLOAT_NAN, -K_FLOAT_INFINITY}),
                 {K_FLOAT_INFINITY, -0.0});
}

TEST(Small_ComplexElementaryFunctions, TheLogOfZeroIsMinusInfinity)
{
    expect_parts(DeviceMath::ComplexLog{}(FloatParts{0, 0}), {-K_FLOAT_INFINITY, 0});
}

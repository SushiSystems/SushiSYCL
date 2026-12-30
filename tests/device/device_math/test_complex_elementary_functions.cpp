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

TEST(Small_ComplexElementaryFunctions, TanhWithoutAnAngleHasAValueAtInfinityAlone)
{
    expect_parts(DeviceMath::ComplexTanh{}(FloatParts{30, K_FLOAT_INFINITY}),
                 {K_FLOAT_NAN, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexTanh{}(FloatParts{-30, K_FLOAT_NAN}),
                 {K_FLOAT_NAN, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexTanh{}(FloatParts{K_FLOAT_INFINITY, K_FLOAT_NAN}), {1, 0});
}

TEST(Small_ComplexElementaryFunctions, InfiniteNumbersFollowAnnexG)
{
    expect_parts(DeviceMath::ComplexExp{}(FloatParts{-K_FLOAT_INFINITY, K_FLOAT_INFINITY}), {0, 0});
    expect_parts(DeviceMath::ComplexExp{}(FloatParts{K_FLOAT_INFINITY, K_FLOAT_NAN}),
                 {K_FLOAT_INFINITY, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexSinh{}(FloatParts{0, K_FLOAT_INFINITY}), {0, K_FLOAT_NAN});
    expect_parts(DeviceMath::ComplexCosh{}(FloatParts{0, K_FLOAT_INFINITY}), {K_FLOAT_NAN, 0});
}

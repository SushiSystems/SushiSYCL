/**************************************************************************/
/* test_complex_power_functions.cpp                                       */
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
 * @file test_complex_power_functions.cpp
 * @brief Tests the logarithm, the power and the square root of complex numbers.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/complex_power_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <complex>

#include "complex_expectations.hpp"

namespace DeviceMath = SushiSYCL::DeviceMath;

TEST(Small_ComplexPowerFunctions, LogGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::log(z);
    };
    expect_the_hosts<DeviceMath::ComplexLog, float>(host);
    expect_the_hosts<DeviceMath::ComplexLog, double>(host);
}

TEST(Small_ComplexPowerFunctions, PowGivesWhatTheHostGives)
{
    const auto cube = [](const std::complex<double>& z)
    {
        return std::pow(z, std::complex<double>(1.5, -0.25));
    };
    const DeviceMath::ComplexParts<double> power{1.5, -0.25};
    const DeviceMath::ComplexParts<double> base{-0.875, 2.75};
    expect_parts(DeviceMath::ComplexPow{}(base, power), cube({-0.875, 2.75}));
}

TEST(Small_ComplexPowerFunctions, LogKeepsItsRealPartNearTheUnitCircle)
{
    const float real = 0.6F;
    const float imaginary = 0.8F;
    const double expected = std::log(std::complex<double>(real, imaginary)).real();
    EXPECT_NEAR(DeviceMath::ComplexLog{}(FloatParts{real, imaginary}).real, expected,
                1e-4 * std::fabs(expected));
}

TEST(Small_ComplexPowerFunctions, TheLogOfZeroIsMinusInfinity)
{
    expect_parts(DeviceMath::ComplexLog{}(FloatParts{0, 0}), {-K_FLOAT_INFINITY, 0});
}

TEST(Small_ComplexPowerFunctions, SqrtGivesWhatTheHostGives)
{
    const auto host = [](const std::complex<double>& z)
    {
        return std::sqrt(z);
    };
    expect_the_hosts<DeviceMath::ComplexSqrt, float>(host);
    expect_the_hosts<DeviceMath::ComplexSqrt, double>(host);
}

TEST(Small_ComplexPowerFunctions, SqrtKeepsToItsSideOfTheCut)
{
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{-4, 0.0F}), {0, 2});
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{-4, -0.0F}), {0, -2});
}

TEST(Small_ComplexPowerFunctions, SqrtHasAPlaceForNumbersOfEverySize)
{
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{2e38F, 0}), {std::sqrt(double(2e38F)), 0});
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{4e-42F, 0}), {std::sqrt(double(4e-42F)), 0});
}

TEST(Small_ComplexPowerFunctions, TheRootOfAnInfiniteNumberFollowsAnnexG)
{
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{K_FLOAT_NAN, -K_FLOAT_INFINITY}),
                 {K_FLOAT_INFINITY, -K_FLOAT_INFINITY});
    expect_parts(DeviceMath::ComplexSqrt{}(FloatParts{-K_FLOAT_INFINITY, 1}),
                 {0, K_FLOAT_INFINITY});
}

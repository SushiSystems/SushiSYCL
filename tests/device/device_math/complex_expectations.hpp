/**************************************************************************/
/* complex_expectations.hpp                                               */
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
 * @file complex_expectations.hpp
 * @brief Compares functions of complex numbers with the host's library and with given values.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#pragma once

#include <cmath>
#include <complex>
#include <limits>

#include <gtest/gtest.h>

#include <SushiSYCL/device_math/complex_functions.hpp>

/// @brief Is a complex number of two `float`s.
using FloatParts = SushiSYCL::DeviceMath::ComplexParts<float>;

/// @brief Is infinity.
inline constexpr float K_FLOAT_INFINITY = std::numeric_limits<float>::infinity();

/// @brief Is no number.
inline constexpr float K_FLOAT_NAN = std::numeric_limits<float>::quiet_NaN();

/// @brief Expects @p found to be @p expected, within @p bound; no number is equal to itself here.
template <typename Number>
void expect_number(Number found, double expected, double bound)
{
    if (std::isnan(expected) || std::isinf(expected))
    {
        EXPECT_EQ(std::isnan(found), std::isnan(expected)) << found;
        EXPECT_EQ(std::isinf(found), std::isinf(expected)) << found;
    }
    else
    {
        EXPECT_NEAR(found, expected, bound);
    }
    EXPECT_TRUE(std::isnan(expected) || std::signbit(found) == std::signbit(expected)) << found;
}

/// @brief Returns @p part, or 0 for one that is not finite.
inline double finite_or_zero(double part)
{
    return std::isfinite(part) ? part : 0;
}

/// @brief Expects both parts of @p found to be those of @p expected, within 8 units in the last
/// place of the magnitude of its finite parts.
template <typename Number>
void expect_parts(const SushiSYCL::DeviceMath::ComplexParts<Number>& found,
                  const std::complex<double>& expected)
{
    const double magnitude =
        std::hypot(finite_or_zero(expected.real()), finite_or_zero(expected.imag()));
    const double bound = 8 * std::numeric_limits<Number>::epsilon() * magnitude;
    expect_number(found.real, expected.real(), bound);
    expect_number(found.imaginary, expected.imag(), bound);
}

/// @brief Expects @p Function to give what @p host gives for `double`, at numbers in every quadrant
/// near 0, near the unit circle and beyond it.
template <typename Function, typename Number, typename Host>
void expect_the_hosts(Host host)
{
    constexpr double K_PARTS[] = {-4, -1.25, -0.875, -0.0078125, 0.0078125, 0.5, 1, 2.75};
    for (const double real : K_PARTS)
    {
        for (const double imaginary : K_PARTS)
        {
            SCOPED_TRACE(testing::Message() << real << " " << imaginary);
            const SushiSYCL::DeviceMath::ComplexParts<Number> z{static_cast<Number>(real),
                                                                static_cast<Number>(imaginary)};
            expect_parts(Function{}(z), host(std::complex<double>(real, imaginary)));
        }
    }
}

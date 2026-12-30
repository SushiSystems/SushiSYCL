/**************************************************************************/
/* test_complex_functions.cpp                                             */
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
 * @file test_complex_functions.cpp
 * @brief Tests the product and the quotient of two complex numbers.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/complex_functions.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace DeviceMath = SushiSYCL::DeviceMath;
using DeviceMath::ComplexDivide;
using DeviceMath::ComplexMultiply;
using Parts = DeviceMath::ComplexParts<double>;

namespace
{
    constexpr double K_INFINITY = std::numeric_limits<double>::infinity();
    constexpr double K_NAN = std::numeric_limits<double>::quiet_NaN();

    /// @brief Asks whether C calls @p number infinite, whatever its other part is.
    bool is_infinite(const Parts& number)
    {
        return std::isinf(number.real) || std::isinf(number.imaginary);
    }
} // namespace

TEST(Small_ComplexFunctions, ConjTurnsTheSignOfTheImaginaryPart)
{
    const Parts conjugate = DeviceMath::ComplexConj{}(Parts{1, 2});
    EXPECT_EQ(conjugate.real, 1);
    EXPECT_EQ(conjugate.imaginary, -2);
}

TEST(Small_ComplexFunctions, ProjFoldsInfiniteNumbersAlone)
{
    const Parts finite = DeviceMath::ComplexProj{}(Parts{-1, 2});
    EXPECT_EQ(finite.real, -1);
    EXPECT_EQ(finite.imaginary, 2);
    const Parts infinite = DeviceMath::ComplexProj{}(Parts{K_NAN, -K_INFINITY});
    EXPECT_EQ(infinite.real, K_INFINITY);
    EXPECT_EQ(infinite.imaginary, 0);
    EXPECT_TRUE(std::signbit(infinite.imaginary));
}

TEST(Small_ComplexFunctions, MultipliesFiniteNumbers)
{
    const Parts product = ComplexMultiply{}(Parts{1, 2}, Parts{3, 4});
    EXPECT_EQ(product.real, -5);
    EXPECT_EQ(product.imaginary, 10);
}

TEST(Small_ComplexFunctions, AProductWithAnInfiniteNumberIsInfinite)
{
    const Parts operands[][2] = {{{K_INFINITY, K_NAN}, {1, 0}},
                                 {{K_INFINITY, K_INFINITY}, {1, 1}},
                                 {{0, 2}, {K_NAN, -K_INFINITY}},
                                 {{K_INFINITY, 0}, {K_INFINITY, K_INFINITY}}};
    for (const auto& [left, right] : operands)
    {
        EXPECT_TRUE(is_infinite(ComplexMultiply{}(left, right)))
            << left.real << " " << left.imaginary << " " << right.real << " " << right.imaginary;
    }
}

TEST(Small_ComplexFunctions, AProductWithNoNumberIsNoNumber)
{
    const Parts product = ComplexMultiply{}(Parts{K_NAN, K_NAN}, Parts{1, 1});
    EXPECT_TRUE(std::isnan(product.real));
    EXPECT_TRUE(std::isnan(product.imaginary));
}

TEST(Small_ComplexFunctions, DividesFiniteNumbers)
{
    const Parts quotient = ComplexDivide{}(Parts{-5, 10}, Parts{3, 4});
    EXPECT_EQ(quotient.real, 1);
    EXPECT_EQ(quotient.imaginary, 2);
}

TEST(Small_ComplexFunctions, DividesByNumbersWhoseSquareHasNoPlaceInTheType)
{
    for (const double size : {1e300, 1e-300})
    {
        const Parts quotient = ComplexDivide{}(Parts{2 * size, 0}, Parts{size, size});
        EXPECT_DOUBLE_EQ(quotient.real, 1) << size;
        EXPECT_DOUBLE_EQ(quotient.imaginary, -1) << size;
    }
}

TEST(Small_ComplexFunctions, ANumberOverZeroIsInfinite)
{
    EXPECT_TRUE(is_infinite(ComplexDivide{}(Parts{1, 0}, Parts{0, 0})));
    EXPECT_TRUE(is_infinite(ComplexDivide{}(Parts{K_NAN, -1}, Parts{0, 0})));
}

TEST(Small_ComplexFunctions, AnInfiniteNumberOverAFiniteOneIsInfinite)
{
    EXPECT_TRUE(is_infinite(ComplexDivide{}(Parts{K_INFINITY, K_NAN}, Parts{1, 1})));
}

TEST(Small_ComplexFunctions, AFiniteNumberOverAnInfiniteOneIsZero)
{
    const Parts quotient = ComplexDivide{}(Parts{1, 1}, Parts{K_INFINITY, K_INFINITY});
    EXPECT_EQ(quotient.real, 0);
    EXPECT_EQ(quotient.imaginary, 0);
}

TEST(Small_ComplexFunctions, ZeroOverZeroIsNoNumber)
{
    const Parts quotient = ComplexDivide{}(Parts{0, 0}, Parts{0, 0});
    EXPECT_TRUE(std::isnan(quotient.real));
    EXPECT_TRUE(std::isnan(quotient.imaginary));
}

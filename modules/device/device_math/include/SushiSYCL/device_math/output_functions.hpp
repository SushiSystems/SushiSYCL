/**************************************************************************/
/* output_functions.hpp                                                   */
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
 * @file output_functions.hpp
 * @brief Declares the functions that give a second result.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Splits a number into a whole one at or below it and the rest.
    struct Fract
    {
            /// @brief Returns the rest, below 1, and writes the whole number to @p whole.
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number& whole) const noexcept
            {
                using Bits = typename FloatFormat<Number>::Bits;
                constexpr auto K_BELOW_ONE =
                    number_of<Number>(static_cast<Bits>(bits_of(Number(1.0F)) - 1U));
                whole = Floor{}(x);
                return static_cast<Number>(
                    Fmin{}(widened(x) - widened(whole), widened(K_BELOW_ONE)));
            }
    };

    /// @brief Splits a number into a fraction and a power of two.
    struct Frexp
    {
            /// @brief Returns the fraction, from one half to 1 or 0, and writes the power of two to
            /// @p exponent, which is 0 for a number that is not finite.
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, int& exponent) const noexcept
            {
                if (!IsFinite{}(x) || magnitude_of(x) == 0)
                {
                    exponent = 0;
                    return x;
                }
                exponent = Ilogb{}(x) + 1;
                // Two steps, since the inverse of the smallest number is too large.
                const int first = exponent / 2;
                return Ldexp{}(Ldexp{}(x, -first), first - exponent);
            }
    };

    /// @brief Computes the logarithm of the gamma function and its sign.
    struct LgammaR
    {
            /// @brief Returns the logarithm and writes 1 or -1 to @p sign.
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, int& sign) const noexcept
            {
                const auto below = Floor{}(widened(x));
                const bool is_between_poles = SignBit{}(x) && below != widened(x);
                const bool is_odd = Fmod{}(below, decltype(below)(2)) != 0;
                const bool is_negative_zero = SignBit{}(x) && widened(x) == 0;
                sign = (is_between_poles && is_odd) || is_negative_zero ? -1 : 1;
                return Lgamma{}(x);
            }
    };

    /// @brief Splits a number into a whole one towards 0 and the rest.
    struct Modf
    {
            /// @brief Returns the rest and writes the whole number to @p whole, both with the sign
            /// of @p x.
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number& whole) const noexcept
            {
                whole = Trunc{}(x);
                return Copysign{}(IsInf{}(x) ? Number(0.0F) : static_cast<Number>(x - whole), x);
            }
    };

    /// @brief Computes the remainder of a division and the end of its quotient.
    struct Remquo
    {
            /// @brief Returns what `Remainder` does and writes the last seven bits of the quotient,
            /// with its sign, to @p quotient.
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number y, int& quotient) const noexcept
            {
                using Wide = WideOf<Number>;
                constexpr Wide K_PERIOD = 128;
                const Wide divisor = Fabs{}(widened(y));
                const Wide dividend = Fabs{}(widened(x));
                const Wide period = divisor * K_PERIOD;
                // A whole number of periods leaves the last seven bits as they are.
                const Wide within = IsFinite{}(period) ? Fmod{}(dividend, period) : dividend;
                const Wide rest = Remainder{}(within, divisor);
                const Wide count = Rint{}((within - rest) / divisor);
                const int bits = IsFinite{}(count) ? static_cast<int>(count) & 0x7F : 0;
                quotient = SignBit{}(x) == SignBit{}(y) ? bits : -bits;
                return Remainder{}(x, y);
            }
    };

    /// @brief Computes the sine and the cosine of an angle.
    struct Sincos
    {
            /// @brief Returns the sine and writes the cosine to @p cosine.
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number& cosine) const noexcept
            {
                WideOf<Number> wide_cosine = 0;
                const auto sine = CurrentTarget::sincos(widened(x), wide_cosine);
                cosine = static_cast<Number>(wide_cosine);
                return static_cast<Number>(sine);
            }
    };
} // namespace SushiSYCL::DeviceMath

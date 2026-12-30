/**************************************************************************/
/* complex_power_functions.hpp                                            */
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
 * @file complex_power_functions.hpp
 * @brief Defines the logarithm, the power and the square root of a complex number.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/complex_elementary_functions.hpp>
#include <SushiSYCL/device_math/complex_functions.hpp>
#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/scaled_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Computes the natural logarithm of a complex number.
    struct ComplexLog
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                return {log_of_magnitude(z), Atan2{}(z.imaginary, z.real)};
            }

        private:
            /// @brief Returns the logarithm of the distance of @p z from 0.
            template <typename Number>
            [[nodiscard]] static Number log_of_magnitude(const ComplexParts<Number>& z) noexcept
            {
                const Number x = Fabs{}(z.real);
                const Number y = Fabs{}(z.imaginary);
                const Number magnitude = Hypot{}(x, y);
                if (magnitude == Number(0) || !AnnexG::is_finite(z))
                {
                    return Log{}(magnitude);
                }
                const Number larger = Fmax{}(x, y);
                const Number smaller = Fmin{}(x, y);
                if (magnitude > Number(0.75) && magnitude < Number(1.5))
                {
                    return Log1p{}(squares_less_one(larger, smaller)) / Number(2);
                }
                const int exponent = Ilogb{}(larger);
                const auto doublings = static_cast<Number>(exponent);
                return Log{}(Hypot{}(Ldexp{}(larger, -exponent), Ldexp{}(smaller, -exponent))) +
                       doublings * LogOfTwo<Number>::K_LOW + doublings * LogOfTwo<Number>::K_HIGH;
            }

            /// @brief Returns the sum of the squares of @p x and @p y less 1, for a sum near 1.
            /// @pre @p x is the larger one.
            template <typename Number>
            [[nodiscard]] static Number squares_less_one(Number x, Number y) noexcept
            {
                // A product of two numbers with half the bits is exact.
                const Number short_x = first_half(x);
                const Number short_y = first_half(y);
                const Number rest_x = x - short_x;
                const Number rest_y = y - short_y;
                const Number squares = (short_x * short_x - Number(1)) + short_y * short_y;
                const Number doubles =
                    (squares + Number(2) * short_x * rest_x) + Number(2) * short_y * rest_y;
                return doubles + (rest_x * rest_x + rest_y * rest_y);
            }

            /// @brief Returns @p x with 0 for the second half of its bits.
            template <typename Number>
            [[nodiscard]] static constexpr Number first_half(Number x) noexcept
            {
                using Format = FloatFormat<Number>;
                using Bits = typename Format::Bits;
                constexpr Bits K_SECOND_HALF =
                    static_cast<Bits>((Bits{1} << (Format::K_FRACTION_BITS / 2 + 1)) - 1);
                return number_of<Number>(static_cast<Bits>(bits_of(x) & ~K_SECOND_HALF));
            }
    };

    /// @brief Raises a complex number to a complex power.
    struct ComplexPow
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& base,
                       const ComplexParts<Number>& power) const noexcept
            {
                return ComplexExp{}(ComplexMultiply{}(power, ComplexLog{}(base)));
            }
    };

    /// @brief Computes the square root whose real part is not negative.
    struct ComplexSqrt
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                if (!AnnexG::is_finite(z))
                {
                    return among_infinities(z);
                }
                const Number x = Fabs{}(z.real);
                const Number y = Fabs{}(z.imaginary);
                const Number larger = Fmax{}(x, y);
                if (larger == Number(0))
                {
                    return {Number(0), z.imaginary};
                }
                // The exponent is even, so its half scales the root.
                const int exponent = Ilogb{}(larger) & ~1;
                const Number near_x = Ldexp{}(x, -exponent);
                const Number near_root =
                    Sqrt{}((near_x + Hypot{}(near_x, Ldexp{}(y, -exponent))) / Number(2));
                const Number root = Ldexp{}(near_root, exponent / 2);
                const Number other = y / (Number(2) * root);
                return z.real >= Number(0)
                           ? ComplexParts<Number>{root, Copysign{}(other, z.imaginary)}
                           : ComplexParts<Number>{other, Copysign{}(root, z.imaginary)};
            }

        private:
            /// @brief Returns the root of a number with a part that is not finite.
            template <typename Number>
            [[nodiscard]] static ComplexParts<Number>
            among_infinities(const ComplexParts<Number>& z) noexcept
            {
                const Number none = AnnexG::no_number<Number>();
                const Number infinity = AnnexG::infinity<Number>();
                if (IsInf{}(z.imaginary))
                {
                    return {infinity, z.imaginary};
                }
                if (!IsInf{}(z.real))
                {
                    return {none, none};
                }
                const Number other = IsNan{}(z.imaginary) ? none : Number(0);
                return SignBit{}(z.real)
                           ? ComplexParts<Number>{other, Copysign{}(infinity, z.imaginary)}
                           : ComplexParts<Number>{infinity, Copysign{}(other, z.imaginary)};
            }
    };
} // namespace SushiSYCL::DeviceMath

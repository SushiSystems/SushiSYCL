/**************************************************************************/
/* derived_functions.hpp                                                  */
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
 * @file derived_functions.hpp
 * @brief Declares the functions computed from those of the target.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Is 1 divided by the ratio of a circle's circumference to its diameter.
    template <typename Number>
    inline constexpr Number K_INVERSE_PI = Number(0.31830988618379067153776752674502872);

/// @brief Declares @p Name, which gives the angle of @p Inverse in half turns.
#define SUSHISYCL_HALF_TURN_FUNCTION(Name, Inverse)                                                \
    struct Name                                                                                    \
    {                                                                                              \
            template <typename Number, typename... Others>                                         \
            [[nodiscard]] Number operator()(Number first, Others... others) const noexcept         \
            {                                                                                      \
                return static_cast<Number>(Inverse{}(widened(first), widened(others)...) *         \
                                           K_INVERSE_PI<WideOf<Number>>);                          \
            }                                                                                      \
    };

    SUSHISYCL_HALF_TURN_FUNCTION(Acospi, Acos)
    SUSHISYCL_HALF_TURN_FUNCTION(Asinpi, Asin)
    SUSHISYCL_HALF_TURN_FUNCTION(Atanpi, Atan)
    SUSHISYCL_HALF_TURN_FUNCTION(Atan2pi, Atan2)

#undef SUSHISYCL_HALF_TURN_FUNCTION

    /// @brief Computes the tangent of an angle in half turns.
    struct Tanpi
    {
            template <typename Number>
            [[nodiscard]] Number operator()(Number x) const noexcept
            {
                return static_cast<Number>(Sinpi{}(widened(x)) / Cospi{}(widened(x)));
            }
    };

    /// @brief Computes how much one number is above another, or 0.
    struct Fdim
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x, Number y) const noexcept
            {
                return x <= y ? Number(0) : x - y;
            }
    };

    /// @brief Multiplies two numbers and adds a third, with one or two roundings.
    struct Mad
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number a, Number b, Number c) const noexcept
            {
                return static_cast<Number>(widened(a) * widened(b) + widened(c));
            }
    };

    /// @brief Picks the number of the larger magnitude, or the larger one of two alike.
    struct Maxmag
    {
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number y) const noexcept
            {
                const auto left = Fabs{}(widened(x));
                const auto right = Fabs{}(widened(y));
                return left > right ? x : right > left ? y : Fmax{}(x, y);
            }
    };

    /// @brief Picks the number of the smaller magnitude, or the smaller one of two alike.
    struct Minmag
    {
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number y) const noexcept
            {
                const auto left = Fabs{}(widened(x));
                const auto right = Fabs{}(widened(y));
                return left < right ? x : right < left ? y : Fmin{}(x, y);
            }
    };

    /// @brief Raises a number that is not negative to a power.
    struct Powr
    {
            /// @brief Returns @p x to the power @p y, and no number where the power has no limit.
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number y) const noexcept
            {
                const bool is_zero = magnitude_of(x) == 0;
                const bool is_undefined = IsNan{}(x) || IsNan{}(y) || (SignBit{}(x) && !is_zero) ||
                                          (is_zero && magnitude_of(y) == 0) ||
                                          (IsInf{}(x) && magnitude_of(y) == 0) ||
                                          (x == Number(1.0F) && IsInf{}(y));
                return is_undefined ? QuietNan<Number>{}(0) : Pow{}(Fabs{}(x), y);
            }
    };

    /// @brief Divides one number by another.
    struct Divide
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x, Number y) const noexcept
            {
                return x / y;
            }
    };

    /// @brief Divides 1 by a number.
    struct Recip
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x) const noexcept
            {
                return Number(1.0F) / x;
            }
    };

    /// @brief Computes the root of a number.
    struct Rootn
    {
            /// @brief Returns the root of the degree @p degree of @p x.
            ///
            /// A negative number has a root when the degree is odd.
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, int degree) const noexcept
            {
                using Wide = WideOf<Number>;
                const bool is_odd = (static_cast<unsigned int>(degree) & 1U) != 0;
                const Wide wide = widened(x);
                if (degree == 0 || (wide < 0 && !is_odd))
                {
                    return QuietNan<Number>{}(0);
                }
                const Wide whole = refined(Fabs{}(wide), Fabs{}(static_cast<Wide>(degree)));
                const Wide root = degree < 0 ? 1 / whole : whole;
                return static_cast<Number>(is_odd ? Copysign{}(root, wide) : root);
            }

        private:
            /// @brief Returns the root of @p x, both numbers not negative.
            ///
            /// The rounding of 1 divided by the degree grows with the logarithm of the number; one
            /// step of Newton's method takes that away.
            template <typename Wide>
            [[nodiscard]] static Wide refined(Wide x, Wide degree) noexcept
            {
                const Wide root = Pow{}(x, 1 / degree);
                const Wide step = (root - x / Pow{}(root, degree - 1)) / degree;
                return IsFinite{}(step) ? root - step : root;
            }
    };
} // namespace SushiSYCL::DeviceMath

/**************************************************************************/
/* complex_functions.hpp                                                  */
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
 * @file complex_functions.hpp
 * @brief Defines complex numbers with their conjugate, projection, product and quotient.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Holds the two parts of a complex number.
    template <typename Number>
    struct ComplexParts
    {
            Number real;      /**< Holds the real part. */
            Number imaginary; /**< Holds the imaginary part. */
    };

    /// @brief Holds the questions and steps by which Annex G of C finds a result among infinities.
    namespace AnnexG
    {
        /// @brief Returns infinity.
        template <typename Number>
        [[nodiscard]] constexpr Number infinity() noexcept
        {
            return number_of<Number>(FloatFormat<Number>::K_EXPONENT);
        }

        /// @brief Returns no number.
        template <typename Number>
        [[nodiscard]] constexpr Number no_number() noexcept
        {
            return QuietNan<Number>{}(0);
        }

        /// @brief Asks whether a part of @p x is infinite.
        template <typename Number>
        [[nodiscard]] constexpr bool is_infinite(const ComplexParts<Number>& x) noexcept
        {
            return IsInf{}(x.real) || IsInf{}(x.imaginary);
        }

        /// @brief Asks whether both parts of @p x are finite.
        template <typename Number>
        [[nodiscard]] constexpr bool is_finite(const ComplexParts<Number>& x) noexcept
        {
            return IsFinite{}(x.real) && IsFinite{}(x.imaginary);
        }

        /// @brief Asks whether neither part of @p x is a number.
        template <typename Number>
        [[nodiscard]] constexpr bool is_no_number(const ComplexParts<Number>& x) noexcept
        {
            return IsNan{}(x.real) && IsNan{}(x.imaginary);
        }

        /// @brief Returns 1 for an infinite number and 0 for another, with its sign.
        template <typename Number>
        [[nodiscard]] Number boxed(Number x) noexcept
        {
            return Copysign{}(IsInf{}(x) ? Number(1) : Number(0), x);
        }

        /// @brief Returns @p x with 1 for each infinite part and 0 for the others.
        template <typename Number>
        [[nodiscard]] ComplexParts<Number> boxed(const ComplexParts<Number>& x) noexcept
        {
            return {boxed(x.real), boxed(x.imaginary)};
        }

        /// @brief Returns 0 with the sign of @p x when it is no number, and @p x otherwise.
        template <typename Number>
        [[nodiscard]] Number without_nan(Number x) noexcept
        {
            return IsNan{}(x) ? Copysign{}(Number(0), x) : x;
        }

        /// @brief Returns @p x with 0 for each part that is no number.
        template <typename Number>
        [[nodiscard]] ComplexParts<Number> without_nan(const ComplexParts<Number>& x) noexcept
        {
            return {without_nan(x.real), without_nan(x.imaginary)};
        }

        /// @brief Returns both parts of @p x times @p factor.
        template <typename Number>
        [[nodiscard]] ComplexParts<Number> scaled(const ComplexParts<Number>& x,
                                                  Number factor) noexcept
        {
            return {factor * x.real, factor * x.imaginary};
        }

        /// @brief Multiplies @p x and @p y as if every part were finite.
        template <typename Number>
        [[nodiscard]] ComplexParts<Number> plain_product(const ComplexParts<Number>& x,
                                                         const ComplexParts<Number>& y) noexcept
        {
            return {x.real * y.real - x.imaginary * y.imaginary,
                    x.real * y.imaginary + x.imaginary * y.real};
        }
    } // namespace AnnexG

    /// @brief Turns the sign of the imaginary part.
    struct ComplexConj
    {
            template <typename Number>
            [[nodiscard]] constexpr ComplexParts<Number>
            operator()(const ComplexParts<Number>& x) const noexcept
            {
                return {x.real, -x.imaginary};
            }
    };

    /// @brief Takes every infinite number to the same point of the Riemann sphere.
    struct ComplexProj
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                return AnnexG::is_infinite(z)
                           ? ComplexParts<Number>{AnnexG::infinity<Number>(),
                                                  Copysign{}(Number(0), z.imaginary)}
                           : z;
            }
    };

    /// @brief Multiplies two complex numbers; an infinite operand gives an infinite product.
    struct ComplexMultiply
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number> operator()(ComplexParts<Number> x,
                                                          ComplexParts<Number> y) const noexcept
            {
                const ComplexParts<Number> product = AnnexG::plain_product(x, y);
                if (!AnnexG::is_no_number(product))
                {
                    return product;
                }
                const bool overflows =
                    IsInf{}(x.real * y.real) || IsInf{}(x.imaginary * y.imaginary) ||
                    IsInf{}(x.real * y.imaginary) || IsInf{}(x.imaginary * y.real);
                const bool is_left_infinite = AnnexG::is_infinite(x);
                const bool is_right_infinite = AnnexG::is_infinite(y);
                if (!is_left_infinite && !is_right_infinite && !overflows)
                {
                    return product;
                }
                x = AnnexG::without_nan(is_left_infinite ? AnnexG::boxed(x) : x);
                y = AnnexG::without_nan(is_right_infinite ? AnnexG::boxed(y) : y);
                return AnnexG::scaled(AnnexG::plain_product(x, y), AnnexG::infinity<Number>());
            }
    };

    /// @brief Divides two complex numbers; a number over 0 is infinite, and one over infinity is 0.
    struct ComplexDivide
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& x, const ComplexParts<Number>& y) const noexcept
            {
                // The divisor is brought near 1, so that its square neither overflows nor vanishes.
                const Number exponent = Logb{}(Fmax{}(Fabs{}(y.real), Fabs{}(y.imaginary)));
                const int shift = IsFinite{}(exponent) ? -static_cast<int>(exponent) : 0;
                const ComplexParts<Number> divisor{Ldexp{}(y.real, shift),
                                                   Ldexp{}(y.imaginary, shift)};
                const Number square =
                    divisor.real * divisor.real + divisor.imaginary * divisor.imaginary;
                const ComplexParts<Number> dividend =
                    AnnexG::plain_product(x, ComplexConj{}(divisor));
                const ComplexParts<Number> quotient{Ldexp{}(dividend.real / square, shift),
                                                    Ldexp{}(dividend.imaginary / square, shift)};
                return AnnexG::is_no_number(quotient)
                           ? among_infinities(x, divisor, square, quotient)
                           : quotient;
            }

        private:
            /// @brief Returns the quotient where the formula found no number.
            template <typename Number>
            [[nodiscard]] static ComplexParts<Number>
            among_infinities(const ComplexParts<Number>& x, const ComplexParts<Number>& y,
                             Number square, const ComplexParts<Number>& quotient) noexcept
            {
                const Number infinity = AnnexG::infinity<Number>();
                if (magnitude_of(square) == 0 && !AnnexG::is_no_number(x))
                {
                    return AnnexG::scaled(x, Copysign{}(infinity, y.real));
                }
                if (AnnexG::is_infinite(x) && AnnexG::is_finite(y))
                {
                    return AnnexG::scaled(
                        AnnexG::plain_product(AnnexG::boxed(x), ComplexConj{}(y)), infinity);
                }
                if (AnnexG::is_infinite(y) && AnnexG::is_finite(x))
                {
                    return AnnexG::scaled(
                        AnnexG::plain_product(x, ComplexConj{}(AnnexG::boxed(y))), Number(0));
                }
                return quotient;
            }
    };
} // namespace SushiSYCL::DeviceMath

/**************************************************************************/
/* complex_inverse_functions.hpp                                          */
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
 * @file complex_inverse_functions.hpp
 * @brief Defines the inverse trigonometric and hyperbolic functions of a complex number.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/complex_elementary_functions.hpp>
#include <SushiSYCL/device_math/complex_functions.hpp>
#include <SushiSYCL/device_math/complex_power_functions.hpp>
#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/scaled_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Is a quarter of a turn.
    template <typename Number>
    inline constexpr Number K_QUARTER_TURN = Number(1.5707963267948966);

    /// @brief Is a number whose square is near the end of its type.
    template <typename Number>
    inline constexpr Number K_FAR = number_of<Number>(
        static_cast<typename FloatFormat<Number>::Bits>(FloatFormat<Number>::K_BIAS * 3 / 2 - 1)
        << FloatFormat<Number>::K_FRACTION_BITS);

    /// @brief Asks whether @p z is so far from 0, or infinite, that 1 is nothing beside its square.
    template <typename Number>
    [[nodiscard]] bool is_far(const ComplexParts<Number>& z) noexcept
    {
        return Fabs{}(z.real) > K_FAR<Number> || Fabs{}(z.imaginary) > K_FAR<Number>;
    }

    /// @brief Returns the logarithm of twice the magnitude of @p z, the size of the inverse sine
    /// and cosine of a number far from 0.
    template <typename Number>
    [[nodiscard]] Number far_size(const ComplexParts<Number>& z) noexcept
    {
        return ComplexLog{}(z).real + (LogOfTwo<Number>::K_HIGH + LogOfTwo<Number>::K_LOW);
    }

    /// @brief Holds the roots the inverse functions of W. Kahan's "Branch Cuts for Complex
    /// Elementary Functions" (1987) start from.
    template <typename Number>
    struct RootsBesideOne
    {
            ComplexParts<Number> below; /**< Holds the root of 1 less the number. */
            ComplexParts<Number> above; /**< Holds the root of 1 and the number. */

            /// @brief Computes the roots for @p z.
            explicit RootsBesideOne(const ComplexParts<Number>& z) noexcept
                : below(ComplexSqrt{}(ComplexParts<Number>{Number(1) - z.real, -z.imaginary})),
                  above(ComplexSqrt{}(ComplexParts<Number>{Number(1) + z.real, z.imaginary}))
            {
            }
    };

    /// @brief Computes the inverse sine of a complex number.
    struct ComplexAsin
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                if (is_far(z))
                {
                    return {Atan2{}(z.real, Fabs{}(z.imaginary)),
                            Copysign{}(far_size(z), z.imaginary)};
                }
                if (!AnnexG::is_finite(z))
                {
                    const Number none = AnnexG::no_number<Number>();
                    return {z.real == Number(0) ? z.real : none, none};
                }
                const RootsBesideOne<Number> root(z);
                return {Atan2{}(z.real, AnnexG::plain_product(root.below, root.above).real),
                        Asinh{}(AnnexG::plain_product(ComplexConj{}(root.below), root.above)
                                    .imaginary)};
            }
    };

    /// @brief Computes the inverse cosine of a complex number.
    struct ComplexAcos
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                if (is_far(z))
                {
                    return {Atan2{}(Fabs{}(z.imaginary), z.real),
                            Copysign{}(far_size(z), -z.imaginary)};
                }
                if (!AnnexG::is_finite(z))
                {
                    const Number none = AnnexG::no_number<Number>();
                    return {z.real == Number(0) ? K_QUARTER_TURN<Number> : none, none};
                }
                const RootsBesideOne<Number> root(z);
                return {Number(2) * Atan2{}(root.below.real, root.above.real),
                        Asinh{}(AnnexG::plain_product(ComplexConj{}(root.above), root.below)
                                    .imaginary)};
            }
    };

    /// @brief Computes the inverse hyperbolic cosine of a complex number.
    struct ComplexAcosh
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                if (is_far(z))
                {
                    return {far_size(z), Atan2{}(z.imaginary, z.real)};
                }
                if (!AnnexG::is_finite(z))
                {
                    const Number none = AnnexG::no_number<Number>();
                    return {none, z.real == Number(0) ? K_QUARTER_TURN<Number> : none};
                }
                const ComplexParts<Number> below =
                    ComplexSqrt{}(ComplexParts<Number>{z.real - Number(1), z.imaginary});
                const ComplexParts<Number> above =
                    ComplexSqrt{}(ComplexParts<Number>{z.real + Number(1), z.imaginary});
                return {Asinh{}(AnnexG::plain_product(ComplexConj{}(below), above).real),
                        Number(2) * Atan2{}(below.imaginary, above.real)};
            }
    };

    /// @brief Computes the inverse hyperbolic tangent of a complex number.
    struct ComplexAtanh
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                const Number x = Fabs{}(z.real);
                const Number y = Fabs{}(z.imaginary);
                if (!AnnexG::is_finite(z))
                {
                    const Number none = AnnexG::no_number<Number>();
                    const bool has_real = AnnexG::is_infinite(z) || x == Number(0);
                    return {has_real ? Copysign{}(Number(0), z.real) : none,
                            has_real && !IsNan{}(z.imaginary)
                                ? Copysign{}(K_QUARTER_TURN<Number>, z.imaginary)
                                : none};
                }
                if (is_far(z))
                {
                    const ComplexParts<Number> inverse =
                        ComplexDivide{}(ComplexParts<Number>{Number(1), Number(0)}, z);
                    return {Copysign{}(inverse.real, z.real),
                            Copysign{}(K_QUARTER_TURN<Number>, z.imaginary)};
                }
                if (x == Number(1))
                {
                    if (y == Number(0))
                    {
                        return {Copysign{}(AnnexG::infinity<Number>(), z.real), z.imaginary};
                    }
                    const Number size = Log{}(Sqrt{}(Sqrt{}(Number(4) + y * y)) / Sqrt{}(y));
                    const Number angle = K_QUARTER_TURN<Number> + Atan{}(y / Number(2));
                    return {Copysign{}(size, z.real), Copysign{}(angle / Number(2), z.imaginary)};
                }
                const Number below = Number(1) - x;
                const Number distance = below * below + y * y;
                return {Copysign{}(Log1p{}(Number(4) * x / distance) / Number(4), z.real),
                        Atan2{}(Number(2) * z.imaginary,
                                below * (Number(1) + x) - y * y) /
                            Number(2)};
            }
    };

    /// @brief Computes the inverse hyperbolic sine of a complex number.
    using ComplexAsinh = TurnedByAQuarter<ComplexAsin>;

    /// @brief Computes the inverse tangent of a complex number.
    using ComplexAtan = TurnedByAQuarter<ComplexAtanh>;
} // namespace SushiSYCL::DeviceMath

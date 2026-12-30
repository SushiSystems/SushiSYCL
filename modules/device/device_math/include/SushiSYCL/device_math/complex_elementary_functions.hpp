/**************************************************************************/
/* complex_elementary_functions.hpp                                       */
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
 * @file complex_elementary_functions.hpp
 * @brief Defines the exponential, trigonometric and hyperbolic functions of a complex number.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/complex_functions.hpp>
#include <SushiSYCL/device_math/scaled_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Computes `e` to a complex power.
    struct ComplexExp
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                if (z.imaginary == Number(0))
                {
                    return {Exp{}(z.real), z.imaginary};
                }
                if (IsFinite{}(z.imaginary))
                {
                    return {ScaledExp{}(z.real, Cos{}(z.imaginary), 0),
                            ScaledExp{}(z.real, Sin{}(z.imaginary), 0)};
                }
                if (IsInf{}(z.real))
                {
                    return SignBit{}(z.real)
                               ? ComplexParts<Number>{Number(0), Number(0)}
                               : ComplexParts<Number>{z.real, AnnexG::no_number<Number>()};
                }
                return {AnnexG::no_number<Number>(), AnnexG::no_number<Number>()};
            }
    };

    /// @brief Computes the hyperbolic cosine of a complex number.
    struct ComplexCosh
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                if (IsFinite{}(z.imaginary))
                {
                    return {ScaledCosh{}(z.real, Cos{}(z.imaginary)),
                            ScaledSinh{}(z.real, Sin{}(z.imaginary))};
                }
                const Number none = AnnexG::no_number<Number>();
                return {IsInf{}(z.real) ? Fabs{}(z.real) : none,
                        z.real == Number(0) ? z.real : none};
            }
    };

    /// @brief Computes the hyperbolic sine of a complex number.
    struct ComplexSinh
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                if (IsFinite{}(z.imaginary))
                {
                    return {ScaledSinh{}(z.real, Cos{}(z.imaginary)),
                            ScaledCosh{}(z.real, Sin{}(z.imaginary))};
                }
                const Number none = AnnexG::no_number<Number>();
                return {IsInf{}(z.real) || z.real == Number(0) ? z.real : none, none};
            }
    };

    /// @brief Computes the hyperbolic tangent of a complex number.
    struct ComplexTanh
    {
            /// @brief Returns the tangent, as W. Kahan's "Branch Cuts for Complex Elementary
            /// Functions" (1987) computes it.
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                const Number none = AnnexG::no_number<Number>();
                const bool has_angle = IsFinite{}(z.imaginary);
                if (IsNan{}(z.real))
                {
                    return {z.real, z.imaginary == Number(0) ? z.imaginary : none};
                }
                // Past this end the real part rounds to 1.
                if (Fabs{}(z.real) > Number(22) && (has_angle || IsInf{}(z.real)))
                {
                    const Number turn =
                        has_angle ? Sin{}(z.imaginary) * Cos{}(z.imaginary) : Number(0);
                    return {Copysign{}(Number(1), z.real),
                            ScaledExp{}(Number(-2) * Fabs{}(z.real), turn, 2)};
                }
                if (!has_angle)
                {
                    return {z.real == Number(0) ? z.real : none, none};
                }
                const Number tangent = Tan{}(z.imaginary);
                const Number sine = Sinh{}(z.real);
                const Number growth = Number(1) + tangent * tangent;
                const Number divisor = Number(1) + growth * sine * sine;
                return {growth * Sqrt{}(Number(1) + sine * sine) * sine / divisor,
                        tangent / divisor};
            }
    };

    /// @brief Computes a function from its counterpart at the number turned by a quarter.
    /// @tparam Counterpart The hyperbolic function of a trigonometric one, or the other way round.
    template <typename Counterpart>
    struct TurnedByAQuarter
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                const ComplexParts<Number> turned =
                    Counterpart{}(ComplexParts<Number>{-z.imaginary, z.real});
                return {turned.imaginary, -turned.real};
            }
    };

    /// @brief Computes the sine of a complex number.
    using ComplexSin = TurnedByAQuarter<ComplexSinh>;

    /// @brief Computes the tangent of a complex number.
    using ComplexTan = TurnedByAQuarter<ComplexTanh>;

    /// @brief Computes the cosine of a complex number.
    struct ComplexCos
    {
            template <typename Number>
            [[nodiscard]] ComplexParts<Number>
            operator()(const ComplexParts<Number>& z) const noexcept
            {
                return ComplexCosh{}(ComplexParts<Number>{-z.imaginary, z.real});
            }
    };
} // namespace SushiSYCL::DeviceMath

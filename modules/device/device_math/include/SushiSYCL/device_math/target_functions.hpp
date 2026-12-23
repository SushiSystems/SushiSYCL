/**************************************************************************/
/* target_functions.hpp                                                   */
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
 * @file target_functions.hpp
 * @brief Declares the functions the target of the compiler pass computes.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/half.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Returns @p value in the type it is computed in.
    template <typename Number>
    [[nodiscard]] constexpr WideOf<Number> widened(Number value) noexcept
    {
        return static_cast<WideOf<Number>>(value);
    }

    /// @brief Returns an exponent unchanged.
    [[nodiscard]] constexpr int widened(int value) noexcept
    {
        return value;
    }

/// @brief Declares @p Name, which calls @p name of the target; a `Half` is computed in `float`.
#define SUSHISYCL_TARGET_FUNCTION(Name, name)                                                      \
    struct Name                                                                                    \
    {                                                                                              \
            template <typename Number, typename... Others>                                         \
            [[nodiscard]] Number operator()(Number first, Others... others) const noexcept         \
            {                                                                                      \
                return static_cast<Number>(                                                        \
                    CurrentTarget::name(widened(first), widened(others)...));                      \
            }                                                                                      \
    };

    SUSHISYCL_TARGET_FUNCTION(Acos, acos)
    SUSHISYCL_TARGET_FUNCTION(Acosh, acosh)
    SUSHISYCL_TARGET_FUNCTION(Asin, asin)
    SUSHISYCL_TARGET_FUNCTION(Asinh, asinh)
    SUSHISYCL_TARGET_FUNCTION(Atan, atan)
    SUSHISYCL_TARGET_FUNCTION(Atan2, atan2)
    SUSHISYCL_TARGET_FUNCTION(Atanh, atanh)
    SUSHISYCL_TARGET_FUNCTION(Cbrt, cbrt)
    SUSHISYCL_TARGET_FUNCTION(Ceil, ceil)
    SUSHISYCL_TARGET_FUNCTION(Copysign, copysign)
    SUSHISYCL_TARGET_FUNCTION(Cos, cos)
    SUSHISYCL_TARGET_FUNCTION(Cosh, cosh)
    SUSHISYCL_TARGET_FUNCTION(Cospi, cospi)
    SUSHISYCL_TARGET_FUNCTION(Erf, erf)
    SUSHISYCL_TARGET_FUNCTION(Erfc, erfc)
    SUSHISYCL_TARGET_FUNCTION(Exp, exp)
    SUSHISYCL_TARGET_FUNCTION(Exp10, exp10)
    SUSHISYCL_TARGET_FUNCTION(Exp2, exp2)
    SUSHISYCL_TARGET_FUNCTION(Expm1, expm1)
    SUSHISYCL_TARGET_FUNCTION(Fabs, fabs)
    SUSHISYCL_TARGET_FUNCTION(Floor, floor)
    SUSHISYCL_TARGET_FUNCTION(Fmax, fmax)
    SUSHISYCL_TARGET_FUNCTION(Fmin, fmin)
    SUSHISYCL_TARGET_FUNCTION(Fmod, fmod)
    SUSHISYCL_TARGET_FUNCTION(Hypot, hypot)
    SUSHISYCL_TARGET_FUNCTION(Ldexp, ldexp)
    SUSHISYCL_TARGET_FUNCTION(Lgamma, lgamma)
    SUSHISYCL_TARGET_FUNCTION(Log, log)
    SUSHISYCL_TARGET_FUNCTION(Log10, log10)
    SUSHISYCL_TARGET_FUNCTION(Log1p, log1p)
    SUSHISYCL_TARGET_FUNCTION(Log2, log2)
    SUSHISYCL_TARGET_FUNCTION(Pow, pow)
    SUSHISYCL_TARGET_FUNCTION(Pown, pown)
    SUSHISYCL_TARGET_FUNCTION(Remainder, remainder)
    SUSHISYCL_TARGET_FUNCTION(Rint, rint)
    SUSHISYCL_TARGET_FUNCTION(Round, round)
    SUSHISYCL_TARGET_FUNCTION(Rsqrt, rsqrt)
    SUSHISYCL_TARGET_FUNCTION(Sin, sin)
    SUSHISYCL_TARGET_FUNCTION(Sinh, sinh)
    SUSHISYCL_TARGET_FUNCTION(Sinpi, sinpi)
    SUSHISYCL_TARGET_FUNCTION(Sqrt, sqrt)
    SUSHISYCL_TARGET_FUNCTION(Tan, tan)
    SUSHISYCL_TARGET_FUNCTION(Tanh, tanh)
    SUSHISYCL_TARGET_FUNCTION(Tgamma, tgamma)
    SUSHISYCL_TARGET_FUNCTION(Trunc, trunc)

#undef SUSHISYCL_TARGET_FUNCTION

    /// @brief Multiplies two numbers and adds a third with one rounding.
    struct Fma
    {
            /// @brief Returns the sum; `double` holds the product of two `Half` without an error.
            template <typename Number>
            [[nodiscard]] Number operator()(Number a, Number b, Number c) const noexcept
            {
                return CurrentTarget::fma(a, b, c);
            }

            [[nodiscard]] Half operator()(Half a, Half b, Half c) const noexcept
            {
                return Half(static_cast<double>(a) * static_cast<double>(b) +
                            static_cast<double>(c));
            }
    };
} // namespace SushiSYCL::DeviceMath

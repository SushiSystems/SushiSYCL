/**************************************************************************/
/* math_primitives.hpp                                                    */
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
 * @file math_primitives.hpp
 * @brief Declares types that offer the math of a target, in whole and in part.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#pragma once

#include <cstdint>

namespace TargetIntrinsicsChecks
{
    /// @brief Computes for `float` and `double`, and turns no 16-bit number into another one.
    struct Math
    {
            template <typename Number>
            static Number acos(Number x);

            template <typename Number>
            static Number acosh(Number x);

            template <typename Number>
            static Number asin(Number x);

            template <typename Number>
            static Number asinh(Number x);

            template <typename Number>
            static Number atan(Number x);

            template <typename Number>
            static Number atanh(Number x);

            template <typename Number>
            static Number cbrt(Number x);

            template <typename Number>
            static Number ceil(Number x);

            template <typename Number>
            static Number cos(Number x);

            template <typename Number>
            static Number cosh(Number x);

            template <typename Number>
            static Number cospi(Number x);

            template <typename Number>
            static Number erf(Number x);

            template <typename Number>
            static Number erfc(Number x);

            template <typename Number>
            static Number exp(Number x);

            template <typename Number>
            static Number exp10(Number x);

            template <typename Number>
            static Number exp2(Number x);

            template <typename Number>
            static Number expm1(Number x);

            template <typename Number>
            static Number fabs(Number x);

            template <typename Number>
            static Number floor(Number x);

            template <typename Number>
            static Number lgamma(Number x);

            template <typename Number>
            static Number log(Number x);

            template <typename Number>
            static Number log10(Number x);

            template <typename Number>
            static Number log1p(Number x);

            template <typename Number>
            static Number log2(Number x);

            template <typename Number>
            static Number rint(Number x);

            template <typename Number>
            static Number round(Number x);

            template <typename Number>
            static Number rsqrt(Number x);

            template <typename Number>
            static Number sin(Number x);

            template <typename Number>
            static Number sinh(Number x);

            template <typename Number>
            static Number sinpi(Number x);

            template <typename Number>
            static Number sqrt(Number x);

            template <typename Number>
            static Number tan(Number x);

            template <typename Number>
            static Number tanh(Number x);

            template <typename Number>
            static Number tgamma(Number x);

            template <typename Number>
            static Number trunc(Number x);

            template <typename Number>
            static Number atan2(Number x, Number y);

            template <typename Number>
            static Number copysign(Number x, Number y);

            template <typename Number>
            static Number fmax(Number x, Number y);

            template <typename Number>
            static Number fmin(Number x, Number y);

            template <typename Number>
            static Number fmod(Number x, Number y);

            template <typename Number>
            static Number hypot(Number x, Number y);

            template <typename Number>
            static Number pow(Number x, Number y);

            template <typename Number>
            static Number remainder(Number x, Number y);

            template <typename Number>
            static Number fma(Number a, Number b, Number c);

            template <typename Number>
            static Number ldexp(Number x, int exponent);

            template <typename Number>
            static Number pown(Number x, int exponent);

            template <typename Number>
            static Number sincos(Number x, Number& cosine);
    };

    /// @brief Offers what `has_math_v` asks for.
    struct MathAndHalf : Math
    {
            static float widen_half(std::uint16_t bits);
            static std::uint16_t narrow_to_half(float value);
            static std::uint16_t narrow_to_half(double value);
    };
} // namespace TargetIntrinsicsChecks

/**************************************************************************/
/* host_math.hpp                                                          */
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
 * @file host_math.hpp
 * @brief Declares the math functions of kernels on the CPU.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <cmath>

namespace SushiSYCL::TargetHost
{
/// @brief Declares @p name for `float` and `double` as the standard library computes it.
#define SUSHISYCL_STANDARD_FUNCTION(name)                                                          \
    template <typename Number, typename... Others>                                                 \
    [[nodiscard]] static Number name(Number first, Others... others) noexcept                      \
    {                                                                                              \
        return std::name(first, others...);                                                        \
    }

    /// @brief Computes the functions of the standard library, and the few it lacks from them.
    struct HostMath
    {
            SUSHISYCL_STANDARD_FUNCTION(acos)
            SUSHISYCL_STANDARD_FUNCTION(acosh)
            SUSHISYCL_STANDARD_FUNCTION(asin)
            SUSHISYCL_STANDARD_FUNCTION(asinh)
            SUSHISYCL_STANDARD_FUNCTION(atan)
            SUSHISYCL_STANDARD_FUNCTION(atan2)
            SUSHISYCL_STANDARD_FUNCTION(atanh)
            SUSHISYCL_STANDARD_FUNCTION(cbrt)
            SUSHISYCL_STANDARD_FUNCTION(ceil)
            SUSHISYCL_STANDARD_FUNCTION(copysign)
            SUSHISYCL_STANDARD_FUNCTION(cos)
            SUSHISYCL_STANDARD_FUNCTION(cosh)
            SUSHISYCL_STANDARD_FUNCTION(erf)
            SUSHISYCL_STANDARD_FUNCTION(erfc)
            SUSHISYCL_STANDARD_FUNCTION(exp)
            SUSHISYCL_STANDARD_FUNCTION(exp2)
            SUSHISYCL_STANDARD_FUNCTION(expm1)
            SUSHISYCL_STANDARD_FUNCTION(fabs)
            SUSHISYCL_STANDARD_FUNCTION(floor)
            SUSHISYCL_STANDARD_FUNCTION(fma)
            SUSHISYCL_STANDARD_FUNCTION(fmax)
            SUSHISYCL_STANDARD_FUNCTION(fmin)
            SUSHISYCL_STANDARD_FUNCTION(fmod)
            SUSHISYCL_STANDARD_FUNCTION(hypot)
            SUSHISYCL_STANDARD_FUNCTION(ldexp)
            SUSHISYCL_STANDARD_FUNCTION(lgamma)
            SUSHISYCL_STANDARD_FUNCTION(log)
            SUSHISYCL_STANDARD_FUNCTION(log10)
            SUSHISYCL_STANDARD_FUNCTION(log1p)
            SUSHISYCL_STANDARD_FUNCTION(log2)
            SUSHISYCL_STANDARD_FUNCTION(pow)
            SUSHISYCL_STANDARD_FUNCTION(remainder)
            SUSHISYCL_STANDARD_FUNCTION(rint)
            SUSHISYCL_STANDARD_FUNCTION(round)
            SUSHISYCL_STANDARD_FUNCTION(sin)
            SUSHISYCL_STANDARD_FUNCTION(sinh)
            SUSHISYCL_STANDARD_FUNCTION(sqrt)
            SUSHISYCL_STANDARD_FUNCTION(tan)
            SUSHISYCL_STANDARD_FUNCTION(tanh)
            SUSHISYCL_STANDARD_FUNCTION(tgamma)
            SUSHISYCL_STANDARD_FUNCTION(trunc)

            /// @brief Returns 10 raised to the power @p x.
            template <typename Number>
            [[nodiscard]] static Number exp10(Number x) noexcept
            {
                return static_cast<Number>(std::pow(10.0, static_cast<double>(x)));
            }

            /// @brief Returns @p x raised to the power @p exponent, which `double` holds exactly.
            template <typename Number>
            [[nodiscard]] static Number pown(Number x, int exponent) noexcept
            {
                return static_cast<Number>(
                    std::pow(static_cast<double>(x), static_cast<double>(exponent)));
            }

            /// @brief Returns 1 divided by the square root of @p x.
            template <typename Number>
            [[nodiscard]] static Number rsqrt(Number x) noexcept
            {
                return Number(1) / std::sqrt(x);
            }

            /// @brief Returns the sine of @p x and writes its cosine to @p cosine.
            template <typename Number>
            [[nodiscard]] static Number sincos(Number x, Number& cosine) noexcept
            {
                cosine = std::cos(x);
                return std::sin(x);
            }

            /// @brief Returns the sine of @p x half turns, which is exact at every quarter turn.
            template <typename Number>
            [[nodiscard]] static Number sinpi(Number x) noexcept
            {
                const QuarterTurn<Number> turn(std::fabs(x));
                // Adding 0 leaves no negative zero at a whole number of half turns.
                const Number sine = turn.sine_after(0) + Number(0);
                return std::signbit(x) ? -sine : sine;
            }

            /// @brief Returns the cosine of @p x half turns, which is exact at every quarter turn.
            template <typename Number>
            [[nodiscard]] static Number cospi(Number x) noexcept
            {
                return QuarterTurn<Number>(std::fabs(x)).sine_after(1) + Number(0);
            }

        private:
            /// @brief Splits an angle into quarter turns and the rest, both without an error.
            template <typename Number>
            class QuarterTurn final
            {
                public:
                    /// @brief Splits @p half_turns, which is not negative.
                    explicit QuarterTurn(Number half_turns) noexcept
                    {
                        const Number within = std::fmod(half_turns, Number(2));
                        const Number quarters = std::rint(within * 2);
                        rest_ = (within - quarters / 2) * Number(3.14159265358979323846);
                        quarters_ = quarters == quarters ? static_cast<int>(quarters) : 0;
                    }

                    /// @brief Returns the sine of the angle and @p more quarter turns.
                    [[nodiscard]] Number sine_after(int more) const noexcept
                    {
                        switch ((quarters_ + more) % 4)
                        {
                            case 0: return std::sin(rest_);
                            case 1: return std::cos(rest_);
                            case 2: return -std::sin(rest_);
                            default: return -std::cos(rest_);
                        }
                    }

                private:
                    Number rest_;
                    int quarters_;
            };
    };

#undef SUSHISYCL_STANDARD_FUNCTION
} // namespace SushiSYCL::TargetHost

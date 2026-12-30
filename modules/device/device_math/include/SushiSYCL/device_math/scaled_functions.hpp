/**************************************************************************/
/* scaled_functions.hpp                                                   */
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
 * @file scaled_functions.hpp
 * @brief Defines exponentials times a factor, for products that fit where the exponential does not.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/choice_functions.hpp>
#include <SushiSYCL/device_math/output_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Holds the natural logarithm of 2 as a sum whose first number has zeros at its end.
    template <typename Number>
    struct LogOfTwo
    {
            static constexpr Number K_HIGH = Number(0x1.62e42fee00000p-1);
            static constexpr Number K_LOW = Number(1.9082149292705877e-10);
    };

    /// @brief Is the case of 32 bits.
    template <>
    struct LogOfTwo<float>
    {
            static constexpr float K_HIGH = 0x1.62e400p-1F;
            static constexpr float K_LOW = 1.42860682e-06F;
    };

    /// @brief Computes `e` to a power times a factor times a power of two; a factor of 0 gives 0.
    struct ScaledExp
    {
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number factor, int exponent) const noexcept
            {
                if (factor == Number(0) || IsNan{}(x))
                {
                    return factor == Number(0) ? factor : x;
                }
                // Past these ends every product is 0 or infinite.
                const Number power = Clamp{}(x, Number(-30000), Number(30000));
                const Number doublings = Rint{}(power / LogOfTwo<Number>::K_HIGH);
                const Number rest = (power - doublings * LogOfTwo<Number>::K_HIGH) -
                                    doublings * LogOfTwo<Number>::K_LOW;
                int factor_exponent = 0;
                const Number fraction = Frexp{}(factor, factor_exponent);
                return Ldexp{}(Exp{}(rest) * fraction,
                               static_cast<int>(doublings) + factor_exponent + exponent);
            }
    };

    /// @brief Computes a hyperbolic cosine times a factor.
    struct ScaledCosh
    {
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number factor) const noexcept
            {
                const Number whole = Cosh{}(x);
                return IsFinite{}(whole) ? whole * factor : ScaledExp{}(Fabs{}(x), factor, -1);
            }
    };

    /// @brief Computes a hyperbolic sine times a factor.
    struct ScaledSinh
    {
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number factor) const noexcept
            {
                const Number whole = Sinh{}(x);
                return IsFinite{}(whole)
                           ? whole * factor
                           : ScaledExp{}(Fabs{}(x), SignBit{}(x) ? -factor : factor, -1);
            }
    };
} // namespace SushiSYCL::DeviceMath

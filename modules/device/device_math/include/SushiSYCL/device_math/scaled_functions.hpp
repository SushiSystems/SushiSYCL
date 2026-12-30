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
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Computes `e` to a power times a factor times a power of two.
    struct ScaledExp
    {
            template <typename Number>
            [[nodiscard]] Number operator()(Number x, Number factor, int exponent) const noexcept
            {
                if (factor == Number(0))
                {
                    return factor;
                }
                const Number whole = Exp{}(x);
                if (IsFinite{}(whole))
                {
                    return Ldexp{}(whole * factor, exponent);
                }
                const Number root = Exp{}(x / Number(2));
                return Ldexp{}(root * factor, exponent) * root;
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

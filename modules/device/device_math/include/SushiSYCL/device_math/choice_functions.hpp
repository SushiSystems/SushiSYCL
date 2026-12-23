/**************************************************************************/
/* choice_functions.hpp                                                   */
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
 * @file choice_functions.hpp
 * @brief Declares the functions that choose between two values.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/integer_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Picks the larger of two numbers, the first of two alike.
    struct Max
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x, Number y) const noexcept
            {
                return x < y ? y : x;
            }
    };

    /// @brief Picks the smaller of two numbers, the first of two alike.
    struct Min
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x, Number y) const noexcept
            {
                return y < x ? y : x;
            }
    };

    /// @brief Keeps a number between two others.
    struct Clamp
    {
            /// @brief Returns @p x, or the end of the span from @p low to @p high it passes; @p low
            /// for no number.
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x, Number low,
                                                      Number high) const noexcept
            {
                if constexpr (is_float_v<Number>)
                {
                    return Fmin{}(Fmax{}(x, low), high);
                }
                else
                {
                    return Min{}(Max{}(x, low), high);
                }
            }
    };

    /// @brief Takes each bit from one of two values.
    struct Bitselect
    {
            /// @brief Returns the bits of @p b where @p choice has a set bit, else those of @p a.
            template <typename Value>
            [[nodiscard]] constexpr Value operator()(Value a, Value b, Value choice) const noexcept
            {
                using Bits = IntegerLike<Value, false>;
                const auto mask = __builtin_bit_cast(Bits, choice);
                return __builtin_bit_cast(Value,
                                          static_cast<Bits>((__builtin_bit_cast(Bits, a) & ~mask) |
                                                            (__builtin_bit_cast(Bits, b) & mask)));
            }
    };
} // namespace SushiSYCL::DeviceMath

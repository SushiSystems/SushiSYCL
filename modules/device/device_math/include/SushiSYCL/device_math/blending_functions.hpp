/**************************************************************************/
/* blending_functions.hpp                                                 */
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
 * @file blending_functions.hpp
 * @brief Declares the functions that scale and blend numbers.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Turns an angle of radians into degrees.
    struct Degrees
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number radians) const noexcept
            {
                using Wide = WideOf<Number>;
                return static_cast<Number>(widened(radians) * Wide(57.295779513082320876798154814));
            }
    };

    /// @brief Turns an angle of degrees into radians.
    struct Radians
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number degrees) const noexcept
            {
                using Wide = WideOf<Number>;
                return static_cast<Number>(widened(degrees) *
                                           Wide(0.017453292519943295769236907685));
            }
    };

    /// @brief Blends two numbers.
    struct Mix
    {
            /// @brief Returns @p x for a share of 0 and @p y for a share of 1.
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x, Number y,
                                                      Number share) const noexcept
            {
                return static_cast<Number>(widened(x) + (widened(y) - widened(x)) * widened(share));
            }
    };

    /// @brief Asks whether a number has reached an edge.
    struct Step
    {
            /// @brief Returns 0 below @p edge and 1 from there on.
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number edge, Number x) const noexcept
            {
                return Number(x < edge ? 0.0F : 1.0F);
            }
    };

    /// @brief Rises from 0 to 1 between two edges, level at both.
    struct Smoothstep
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number low, Number high,
                                                      Number x) const noexcept
            {
                const auto along = (widened(x) - widened(low)) / (widened(high) - widened(low));
                const auto within = along < 0   ? decltype(along)(0)
                                    : along > 1 ? decltype(along)(1)
                                                : along;
                return static_cast<Number>(within * within * (3 - 2 * within));
            }
    };

    /// @brief Finds the sign of a number.
    struct Sign
    {
            /// @brief Returns 1 or -1, @p x itself when it is a zero, and 0 for no number.
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x) const noexcept
            {
                return x > 0 ? Number(1.0F) : x < 0 ? Number(-1.0F) : x == 0 ? x : Number(0.0F);
            }
    };
} // namespace SushiSYCL::DeviceMath

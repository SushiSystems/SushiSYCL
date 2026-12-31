/**************************************************************************/
/* bit_functions.hpp                                                      */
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
 * @file bit_functions.hpp
 * @brief Declares the functions that read or change the bits of a number.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/device_math/float_format.hpp>

namespace SushiSYCL::DeviceMath
{
    /// @brief Returns the bits of @p value without the sign.
    template <typename Number>
    [[nodiscard]] constexpr typename FloatFormat<Number>::Bits magnitude_of(Number value) noexcept
    {
        using Format = FloatFormat<Number>;
        return static_cast<typename Format::Bits>(bits_of(value) & ~Format::K_SIGN);
    }

    /// @brief Asks whether a number is no number.
    /// @see docs/design/DEVICE_LIBRARY/README.md
    struct IsNan
    {
            template <typename Number>
            [[nodiscard]] constexpr bool operator()(Number x) const noexcept
            {
#if defined(__FINITE_MATH_ONLY__) && !__FINITE_MATH_ONLY__
                if constexpr (std::is_same_v<Number, float>)
                {
                    return __builtin_isnan(x);
                }
#endif
                return magnitude_of(x) > FloatFormat<Number>::K_EXPONENT;
            }
    };

    /// @brief Asks whether a number is infinite.
    struct IsInf
    {
            template <typename Number>
            [[nodiscard]] constexpr bool operator()(Number x) const noexcept
            {
                return magnitude_of(x) == FloatFormat<Number>::K_EXPONENT;
            }
    };

    /// @brief Asks whether a number is neither infinite nor no number.
    struct IsFinite
    {
            template <typename Number>
            [[nodiscard]] constexpr bool operator()(Number x) const noexcept
            {
                return magnitude_of(x) < FloatFormat<Number>::K_EXPONENT;
            }
    };

    /// @brief Asks whether a number is finite, not 0 and stored with its first bit left out.
    struct IsNormal
    {
            template <typename Number>
            [[nodiscard]] constexpr bool operator()(Number x) const noexcept
            {
                return IsFinite{}(x) && magnitude_of(x) > FloatFormat<Number>::K_FRACTION;
            }
    };

    /// @brief Asks whether the sign of a number is set.
    struct SignBit
    {
            template <typename Number>
            [[nodiscard]] constexpr bool operator()(Number x) const noexcept
            {
                return (bits_of(x) & FloatFormat<Number>::K_SIGN) != 0;
            }
    };

    /// @brief Makes a quiet NaN that carries as much of a code as fits.
    /// @tparam Number The type of the NaN.
    template <typename Number>
    struct QuietNan
    {
            [[nodiscard]] constexpr Number
            operator()(typename FloatFormat<Number>::Bits code) const noexcept
            {
                using Format = FloatFormat<Number>;
                return number_of<Number>(static_cast<typename Format::Bits>(
                    Format::K_QUIET_NAN | (code & Format::K_FRACTION)));
            }
    };

    /// @brief Finds the number next to one in the direction of another.
    struct Nextafter
    {
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number from, Number to) const noexcept
            {
                using Format = FloatFormat<Number>;
                using Bits = typename Format::Bits;
                if (IsNan{}(from) || IsNan{}(to))
                {
                    return QuietNan<Number>{}(0);
                }
                if (from == to)
                {
                    return to;
                }
                const Bits bits = bits_of(from);
                if (magnitude_of(from) == 0)
                {
                    return number_of<Number>(
                        static_cast<Bits>((bits_of(to) & Format::K_SIGN) | 1U));
                }
                const bool grows = (from < to) != SignBit{}(from);
                return number_of<Number>(static_cast<Bits>(grows ? bits + 1U : bits - 1U));
            }
    };

    /// @brief Finds the power of two at or below the magnitude of a number.
    struct Ilogb
    {
            /// @brief Returns the exponent; the smallest `int` for 0, the largest for infinity and
            /// for no number.
            template <typename Number>
            [[nodiscard]] constexpr int operator()(Number x) const noexcept
            {
                using Format = FloatFormat<Number>;
                const auto magnitude = static_cast<std::uint64_t>(magnitude_of(x));
                if (magnitude == 0)
                {
                    return -0x7FFFFFFF - 1;
                }
                if (!IsFinite{}(x))
                {
                    return 0x7FFFFFFF;
                }
                if (magnitude > Format::K_FRACTION)
                {
                    return static_cast<int>(magnitude >> Format::K_FRACTION_BITS) - Format::K_BIAS;
                }
                const int first_bit = 63 - __builtin_clzll(magnitude);
                return first_bit - Format::K_FRACTION_BITS + 1 - Format::K_BIAS;
            }
    };

    /// @brief Finds the power of two at or below the magnitude of a number, as a number.
    struct Logb
    {
            /// @brief Returns the exponent; minus infinity for 0 and infinity for infinity.
            template <typename Number>
            [[nodiscard]] constexpr Number operator()(Number x) const noexcept
            {
                using Format = FloatFormat<Number>;
                using Bits = typename Format::Bits;
                if (magnitude_of(x) == 0)
                {
                    return number_of<Number>(
                        static_cast<Bits>(Format::K_SIGN | Format::K_EXPONENT));
                }
                return IsFinite{}(x) ? static_cast<Number>(Ilogb{}(x))
                                     : number_of<Number>(magnitude_of(x));
            }
    };
} // namespace SushiSYCL::DeviceMath

/**************************************************************************/
/* float_format.hpp                                                       */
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
 * @file float_format.hpp
 * @brief Declares how the bits of a floating-point number are laid out.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::DeviceMath
{
    /// @brief Holds the masks of an IEEE 754 format.
    /// @tparam FractionBits The bits of the fraction, without the first one, which is not stored.
    template <typename UnsignedBits, int FractionBits>
    struct IeeeFormat
    {
            using Bits = UnsignedBits;

            static constexpr int K_FRACTION_BITS = FractionBits;
            static constexpr Bits K_SIGN = static_cast<Bits>(Bits{1} << (sizeof(Bits) * 8 - 1));
            static constexpr Bits K_FRACTION = static_cast<Bits>((Bits{1} << FractionBits) - 1);
            static constexpr Bits K_EXPONENT = static_cast<Bits>(~(K_SIGN | K_FRACTION));
            static constexpr Bits K_QUIET_NAN =
                static_cast<Bits>(K_EXPONENT | Bits{1} << (FractionBits - 1));

            /// @brief Is what the stored exponent of 1 is.
            static constexpr int K_BIAS = static_cast<int>(K_EXPONENT >> FractionBits) / 2;
    };

    /// @brief Says that @p Number is no floating-point number of devices.
    template <typename Number>
    struct FloatFormat
    {
            static constexpr bool K_IS_FLOAT = false;
    };

    /// @brief Is the case of 32 bits.
    template <>
    struct FloatFormat<float> : IeeeFormat<std::uint32_t, 23>
    {
            using Wide = float;
            static constexpr bool K_IS_FLOAT = true;
    };

    /// @brief Is the case of 64 bits.
    template <>
    struct FloatFormat<double> : IeeeFormat<std::uint64_t, 52>
    {
            using Wide = double;
            static constexpr bool K_IS_FLOAT = true;
    };

    /// @brief Says whether @p Number is `float`, `double` or `Half`.
    template <typename Number>
    inline constexpr bool is_float_v = FloatFormat<Number>::K_IS_FLOAT;

    /// @brief Names the type @p Number is computed in: `float` for `Half`, itself for the others.
    template <typename Number>
    using WideOf = typename FloatFormat<Number>::Wide;

    /// @brief Returns the bits of @p value.
    template <typename Number>
    [[nodiscard]] constexpr typename FloatFormat<Number>::Bits bits_of(Number value) noexcept
    {
        return __builtin_bit_cast(typename FloatFormat<Number>::Bits, value);
    }

    /// @brief Returns the number that has the bits @p bits.
    template <typename Number>
    [[nodiscard]] constexpr Number number_of(typename FloatFormat<Number>::Bits bits) noexcept
    {
        return __builtin_bit_cast(Number, bits);
    }
} // namespace SushiSYCL::DeviceMath

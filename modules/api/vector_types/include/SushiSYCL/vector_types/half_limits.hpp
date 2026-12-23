/**************************************************************************/
/* half_limits.hpp                                                        */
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
 * @file half_limits.hpp
 * @brief Specialises `std::numeric_limits` for `sycl::half`.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <cstdint>
#include <limits>

#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/vector_types/half.hpp>

/// @brief Says what an IEEE 754 binary16 number holds.
template <>
class std::numeric_limits<sycl::half>
{
        using Half = sycl::half;

        /// @brief Returns the number that has the bits @p bits.
        [[nodiscard]] static constexpr Half from_bits(std::uint16_t bits) noexcept
        {
            return SushiSYCL::DeviceMath::number_of<Half>(bits);
        }

    public:
        static constexpr bool is_specialized = true;
        static constexpr bool is_signed = true;
        static constexpr bool is_integer = false;
        static constexpr bool is_exact = false;
        static constexpr bool has_infinity = true;
        static constexpr bool has_quiet_NaN = true;
        static constexpr bool has_signaling_NaN = true;
        static constexpr bool is_iec559 = true;
        static constexpr bool is_bounded = true;
        static constexpr bool is_modulo = false;
        static constexpr bool traps = false;
        static constexpr bool tinyness_before = false;
        static constexpr std::float_round_style round_style = std::round_to_nearest;
        static constexpr int digits = 11;
        static constexpr int digits10 = 3;
        static constexpr int max_digits10 = 5;
        static constexpr int radix = 2;
        static constexpr int min_exponent = -13;
        static constexpr int min_exponent10 = -4;
        static constexpr int max_exponent = 16;
        static constexpr int max_exponent10 = 4;

        /// @brief Returns the smallest positive number with every digit.
        [[nodiscard]] static constexpr Half(min)() noexcept
        {
            return from_bits(0x0400);
        }

        /// @brief Returns the largest number, 65504.
        [[nodiscard]] static constexpr Half(max)() noexcept
        {
            return from_bits(0x7BFF);
        }

        /// @brief Returns the number furthest below 0.
        [[nodiscard]] static constexpr Half lowest() noexcept
        {
            return from_bits(0xFBFF);
        }

        /// @brief Returns how far the number after 1 is from 1.
        [[nodiscard]] static constexpr Half epsilon() noexcept
        {
            return from_bits(0x1400);
        }

        /// @brief Returns the largest error of a rounding, in units of the last digit.
        [[nodiscard]] static constexpr Half round_error() noexcept
        {
            return from_bits(0x3800);
        }

        /// @brief Returns infinity.
        [[nodiscard]] static constexpr Half infinity() noexcept
        {
            return from_bits(0x7C00);
        }

        /// @brief Returns a NaN that signals nothing.
        [[nodiscard]] static constexpr Half quiet_NaN() noexcept
        {
            return from_bits(0x7E00);
        }

        /// @brief Returns a NaN that signals.
        [[nodiscard]] static constexpr Half signaling_NaN() noexcept
        {
            return from_bits(0x7D00);
        }

        /// @brief Returns the smallest positive number.
        [[nodiscard]] static constexpr Half denorm_min() noexcept
        {
            return from_bits(0x0001);
        }
};

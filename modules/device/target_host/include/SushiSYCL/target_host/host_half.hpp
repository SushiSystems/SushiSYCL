/**************************************************************************/
/* host_half.hpp                                                          */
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
 * @file host_half.hpp
 * @brief Declares how the CPU converts 16-bit floating-point numbers.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::TargetHost
{
    /**
     * @brief Converts between the bits of an IEEE 754 binary16 number and wider numbers.
     *
     * It computes with integers and `float` alone. A conversion the compiler makes itself calls a
     * function of its runtime library, which no Windows program links by default.
     */
    struct HostHalf
    {
            /// @brief Returns the number that has the bits @p bits.
            [[nodiscard]] static constexpr float widen_half(std::uint16_t bits) noexcept
            {
                const std::uint32_t sign = (bits & 0x8000U) << 16;
                const std::uint32_t magnitude = (bits & 0x7FFFU) << 13;
                if (magnitude >= K_INFINITY << 13)
                {
                    return from_bits(sign | 0x7F800000U | magnitude);
                }
                if (magnitude < K_SMALLEST_NORMAL << 13)
                {
                    // The subtraction moves the fraction up to its first set bit.
                    const float shifted = from_bits(magnitude + 0x38800000U);
                    return from_bits(sign | to_bits(shifted - from_bits(0x38800000U)));
                }
                return from_bits(sign | (magnitude + K_REBIAS));
            }

            /// @brief Returns the bits of the number nearest to @p value, the even one of two.
            [[nodiscard]] static constexpr std::uint16_t narrow_to_half(float value) noexcept
            {
                const std::uint32_t bits = to_bits(value);
                const std::uint32_t magnitude = bits & 0x7FFFFFFFU;
                return static_cast<std::uint16_t>((bits >> 16 & 0x8000U) |
                                                  narrow_magnitude(magnitude));
            }

            /// @brief Returns the bits of the number nearest to @p value, rounded once.
            [[nodiscard]] static constexpr std::uint16_t narrow_to_half(double value) noexcept
            {
                const auto bits = __builtin_bit_cast(std::uint64_t, value);
                const std::uint64_t magnitude = bits & 0x7FFFFFFFFFFFFFFFU;
                const auto sign = static_cast<std::uint32_t>(bits >> 48 & 0x8000U);
                if (magnitude > 0x7FF0000000000000U)
                {
                    const auto payload = static_cast<std::uint32_t>(magnitude >> 42 & 0x3FFU);
                    return static_cast<std::uint16_t>(sign | K_QUIET_NAN | payload);
                }
                if (magnitude >= 0x40F0000000000000U)
                {
                    return static_cast<std::uint16_t>(sign | K_INFINITY);
                }
                // A set last bit stands for the bits a float lacks, so it never makes a tie.
                constexpr std::uint64_t K_LOST = (std::uint64_t{1} << 29) - 1;
                const std::uint64_t sticky =
                    (magnitude & K_LOST) != 0 ? K_LOST + 1 : std::uint64_t{0};
                const auto odd =
                    static_cast<float>(__builtin_bit_cast(double, (magnitude & ~K_LOST) | sticky));
                return static_cast<std::uint16_t>(sign | narrow_magnitude(to_bits(odd)));
            }

        private:
            static constexpr std::uint32_t K_INFINITY = 0x7C00U;
            static constexpr std::uint32_t K_QUIET_NAN = 0x7E00U;
            static constexpr std::uint32_t K_SMALLEST_NORMAL = 0x0400U;

            /// @brief Is the difference of the two exponent biases at the place of the exponent.
            static constexpr std::uint32_t K_REBIAS = (127U - 15U) << 23;

            /// @brief Returns the bits of the 16-bit number nearest to a positive number.
            /// @param magnitude Are the bits of that number as a `float`.
            [[nodiscard]] static constexpr std::uint32_t
            narrow_magnitude(std::uint32_t magnitude) noexcept
            {
                if (magnitude > 0x7F800000U)
                {
                    return K_QUIET_NAN | (magnitude >> 13 & 0x3FFU);
                }
                if (magnitude >= 0x47800000U)
                {
                    return K_INFINITY;
                }
                if (magnitude < 0x38800000U)
                {
                    // The last bit of a sum near one half is worth the smallest 16-bit number.
                    return to_bits(from_bits(magnitude) + 0.5F) - to_bits(0.5F);
                }
                const std::uint32_t is_odd = magnitude >> 13 & 1U;
                return (magnitude - K_REBIAS + 0x0FFFU + is_odd) >> 13;
            }

            /// @brief Returns the number that has the bits @p bits.
            [[nodiscard]] static constexpr float from_bits(std::uint32_t bits) noexcept
            {
                return __builtin_bit_cast(float, bits);
            }

            /// @brief Returns the bits of @p value.
            [[nodiscard]] static constexpr std::uint32_t to_bits(float value) noexcept
            {
                return __builtin_bit_cast(std::uint32_t, value);
            }
    };
} // namespace SushiSYCL::TargetHost

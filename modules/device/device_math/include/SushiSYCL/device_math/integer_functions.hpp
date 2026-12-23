/**************************************************************************/
/* integer_functions.hpp                                                  */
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
 * @file integer_functions.hpp
 * @brief Declares the functions of integers.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace SushiSYCL::DeviceMath
{
    /// @brief Names the integer of @p Bytes bytes.
    template <std::size_t Bytes, bool IsSigned>
    struct SizedInteger;

    template <>
    struct SizedInteger<1, true>
    {
            using Type = std::int8_t;
    };

    template <>
    struct SizedInteger<1, false>
    {
            using Type = std::uint8_t;
    };

    template <>
    struct SizedInteger<2, true>
    {
            using Type = std::int16_t;
    };

    template <>
    struct SizedInteger<2, false>
    {
            using Type = std::uint16_t;
    };

    template <>
    struct SizedInteger<4, true>
    {
            using Type = std::int32_t;
    };

    template <>
    struct SizedInteger<4, false>
    {
            using Type = std::uint32_t;
    };

    template <>
    struct SizedInteger<8, true>
    {
            using Type = std::int64_t;
    };

    template <>
    struct SizedInteger<8, false>
    {
            using Type = std::uint64_t;
    };

    template <>
    struct SizedInteger<16, true>
    {
            using Type = __int128_t;
    };

    template <>
    struct SizedInteger<16, false>
    {
            using Type = __uint128_t;
    };

    /// @brief Names the integer with as many bits as @p Value has, signed or not.
    template <typename Value, bool IsSigned>
    using IntegerLike = typename SizedInteger<sizeof(Value), IsSigned>::Type;

    /// @brief Names the integer that holds the product of two @p Integer.
    template <typename Integer>
    using ProductOf = typename SizedInteger<sizeof(Integer) * 2, std::is_signed_v<Integer>>::Type;

    /// @brief Counts the bits of @p Integer.
    template <typename Integer>
    inline constexpr int K_BIT_COUNT = static_cast<int>(sizeof(Integer) * 8);

    /// @brief Is the largest @p Integer.
    template <typename Integer>
    inline constexpr Integer K_LARGEST = static_cast<Integer>(
        static_cast<IntegerLike<Integer, false>>(~IntegerLike<Integer, false>{0}) >>
        (std::is_signed_v<Integer> ? 1 : 0));

    /// @brief Is the smallest @p Integer.
    template <typename Integer>
    inline constexpr Integer K_SMALLEST = static_cast<Integer>(~K_LARGEST<Integer>);

    /// @brief Finds how far an integer is from 0.
    struct Abs
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x) const noexcept
            {
                using Unsigned = IntegerLike<Integer, false>;
                return x < 0 ? static_cast<Integer>(Unsigned{0} - static_cast<Unsigned>(x)) : x;
            }
    };

    /// @brief Finds how far two integers are from each other.
    struct AbsDiff
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer y) const noexcept
            {
                using Unsigned = IntegerLike<Integer, false>;
                const auto left = static_cast<Unsigned>(x);
                const auto right = static_cast<Unsigned>(y);
                return static_cast<Integer>(x < y ? right - left : left - right);
            }
    };

    /// @brief Adds two integers and stays at the end of the type a sum would pass.
    struct AddSat
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer y) const noexcept
            {
                Integer sum = 0;
                if (!__builtin_add_overflow(x, y, &sum))
                {
                    return sum;
                }
                return x < 0 ? K_SMALLEST<Integer> : K_LARGEST<Integer>;
            }
    };

    /// @brief Subtracts and stays at the end of the type a difference would pass.
    struct SubSat
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer y) const noexcept
            {
                Integer difference = 0;
                if (!__builtin_sub_overflow(x, y, &difference))
                {
                    return difference;
                }
                return x < y ? K_SMALLEST<Integer> : K_LARGEST<Integer>;
            }
    };

    /// @brief Finds the middle of two integers, rounded down.
    struct Hadd
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer y) const noexcept
            {
                return static_cast<Integer>((x & y) + ((x ^ y) >> 1));
            }
    };

    /// @brief Finds the middle of two integers, rounded up.
    struct Rhadd
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer y) const noexcept
            {
                return static_cast<Integer>((x | y) - ((x ^ y) >> 1));
            }
    };

    /// @brief Counts the bits before the first set one.
    struct Clz
    {
            /// @brief Returns the count, which is every bit for 0.
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x) const noexcept
            {
                const std::uint64_t bits = static_cast<IntegerLike<Integer, false>>(x);
                const int count = bits == 0 ? K_BIT_COUNT<Integer>
                                            : __builtin_clzll(bits) - 64 + K_BIT_COUNT<Integer>;
                return static_cast<Integer>(count);
            }
    };

    /// @brief Counts the bits after the last set one.
    struct Ctz
    {
            /// @brief Returns the count, which is every bit for 0.
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x) const noexcept
            {
                const std::uint64_t bits = static_cast<IntegerLike<Integer, false>>(x);
                return static_cast<Integer>(bits == 0 ? K_BIT_COUNT<Integer>
                                                      : __builtin_ctzll(bits));
            }
    };

    /// @brief Counts the set bits.
    struct Popcount
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x) const noexcept
            {
                const std::uint64_t bits = static_cast<IntegerLike<Integer, false>>(x);
                return static_cast<Integer>(__builtin_popcountll(bits));
            }
    };

    /// @brief Finds the upper half of a product.
    struct MulHi
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer y) const noexcept
            {
                const auto product =
                    static_cast<ProductOf<Integer>>(x) * static_cast<ProductOf<Integer>>(y);
                return static_cast<Integer>(product >> K_BIT_COUNT<Integer>);
            }
    };

    /// @brief Adds to the upper half of a product; a sum that does not fit wraps around.
    struct MadHi
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer a, Integer b,
                                                       Integer c) const noexcept
            {
                using Unsigned = IntegerLike<Integer, false>;
                return static_cast<Integer>(static_cast<Unsigned>(MulHi{}(a, b)) +
                                            static_cast<Unsigned>(c));
            }
    };

    /// @brief Multiplies, adds and stays at the end of the type the result would pass.
    struct MadSat
    {
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer a, Integer b,
                                                       Integer c) const noexcept
            {
                using Product = ProductOf<Integer>;
                const auto exact = static_cast<Product>(
                    static_cast<Product>(a) * static_cast<Product>(b) + static_cast<Product>(c));
                if (exact > static_cast<Product>(K_LARGEST<Integer>))
                {
                    return K_LARGEST<Integer>;
                }
                return exact < static_cast<Product>(K_SMALLEST<Integer>)
                           ? K_SMALLEST<Integer>
                           : static_cast<Integer>(exact);
            }
    };

    /// @brief Moves the bits to the left, back in from the right.
    struct Rotate
    {
            /// @brief Returns @p x moved by @p count bits, counted modulo the bits of the type.
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer count) const noexcept
            {
                using Unsigned = IntegerLike<Integer, false>;
                constexpr unsigned int K_LAST = K_BIT_COUNT<Integer> - 1;
                const auto bits = static_cast<Unsigned>(x);
                const unsigned int left = static_cast<unsigned int>(count) & K_LAST;
                const unsigned int right = (0U - left) & K_LAST;
                return static_cast<Integer>(static_cast<Unsigned>(bits << left) | bits >> right);
            }
    };

    /// @brief Joins two integers into one of twice the bits.
    struct Upsample
    {
            /// @brief Returns the bits of @p high followed by those of @p low.
            template <typename High, typename Low>
            [[nodiscard]] constexpr ProductOf<High> operator()(High high, Low low) const noexcept
            {
                using Bits = typename SizedInteger<sizeof(High) * 2, false>::Type;
                return static_cast<ProductOf<High>>(
                    static_cast<Bits>(static_cast<Bits>(high) << K_BIT_COUNT<High>) | low);
            }
    };

    /// @brief Multiplies two integers of 24 bits.
    struct Mul24
    {
            /// @brief Returns the last 32 bits of the product.
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer y) const noexcept
            {
                return static_cast<Integer>(static_cast<std::uint32_t>(x) *
                                            static_cast<std::uint32_t>(y));
            }
    };

    /// @brief Multiplies two integers of 24 bits and adds one of 32.
    struct Mad24
    {
            /// @brief Returns the last 32 bits of the sum.
            template <typename Integer>
            [[nodiscard]] constexpr Integer operator()(Integer x, Integer y,
                                                       Integer z) const noexcept
            {
                return static_cast<Integer>(static_cast<std::uint32_t>(x) *
                                                static_cast<std::uint32_t>(y) +
                                            static_cast<std::uint32_t>(z));
            }
    };
} // namespace SushiSYCL::DeviceMath

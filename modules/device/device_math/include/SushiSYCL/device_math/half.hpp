/**************************************************************************/
/* half.hpp                                                               */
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
 * @file half.hpp
 * @brief Declares the 16-bit floating-point number.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/device_math/float_format.hpp>

/// @brief Holds `Half` and its operators alone, since an unqualified call that takes a `Half`
/// also looks in this namespace.
namespace SushiSYCL::Binary16
{
    class Half;

    /// @brief Names what an operator between a `Half` and an @p Other gives.
    ///
    /// An integer becomes a `Half`; beside a wider floating-point number the result is as wide.
    template <typename Other>
    using BesideHalf =
        std::enable_if_t<std::is_arithmetic_v<Other>,
                         std::conditional_t<std::is_floating_point_v<Other>, Other, Half>>;

/// @brief Declares the operator @p op between two numbers, one of them at least a `Half`.
#define SUSHISYCL_HALF_ARITHMETIC(op)                                                              \
    [[nodiscard]] friend constexpr Half operator op(Half left, Half right) noexcept                \
    {                                                                                              \
        return Half(static_cast<float>(left) op static_cast<float>(right));                        \
    }                                                                                              \
    template <typename Other>                                                                      \
    [[nodiscard]] friend constexpr BesideHalf<Other> operator op(Half left, Other right) noexcept  \
    {                                                                                              \
        return static_cast<BesideHalf<Other>>(left) op static_cast<BesideHalf<Other>>(right);      \
    }                                                                                              \
    template <typename Other>                                                                      \
    [[nodiscard]] friend constexpr BesideHalf<Other> operator op(Other left, Half right) noexcept  \
    {                                                                                              \
        return static_cast<BesideHalf<Other>>(left) op static_cast<BesideHalf<Other>>(right);      \
    }                                                                                              \
    friend constexpr Half& operator op##=(Half & left, Half right) noexcept                        \
    {                                                                                              \
        return left = left op right;                                                               \
    }                                                                                              \
    template <typename Other, typename Result = BesideHalf<Other>>                                 \
    friend constexpr Half& operator op##=(Half & left, Other right) noexcept                       \
    {                                                                                              \
        return left = Half(static_cast<Result>(left) op static_cast<Result>(right));               \
    }

/// @brief Declares the comparison @p op of two numbers, one of them at least a `Half`.
#define SUSHISYCL_HALF_COMPARISON(op)                                                              \
    [[nodiscard]] friend constexpr bool operator op(Half left, Half right) noexcept                \
    {                                                                                              \
        return static_cast<float>(left) op static_cast<float>(right);                              \
    }                                                                                              \
    template <typename Other, typename Common = BesideHalf<Other>>                                 \
    [[nodiscard]] friend constexpr bool operator op(Half left, Other right) noexcept               \
    {                                                                                              \
        return static_cast<Common>(left) op static_cast<Common>(right);                            \
    }                                                                                              \
    template <typename Other, typename Common = BesideHalf<Other>>                                 \
    [[nodiscard]] friend constexpr bool operator op(Other left, Half right) noexcept               \
    {                                                                                              \
        return static_cast<Common>(left) op static_cast<Common>(right);                            \
    }

    /**
     * @brief Holds an IEEE 754 binary16 number.
     *
     * An operation computes in `float` and rounds its result, which gives what an operation of 16
     * bits alone would: `float` has more than twice the bits a sum, product or quotient needs.
     */
    class Half final
    {
        public:
            /// @brief Leaves the number without a value, as `float` does.
            Half() noexcept = default;

            /// @brief Holds the number nearest to @p value.
            constexpr Half(float value) noexcept : bits_(CurrentTarget::narrow_to_half(value))
            {
            }

            /// @brief Holds the number nearest to @p value.
            constexpr Half(double value) noexcept : bits_(CurrentTarget::narrow_to_half(value))
            {
            }

            /// @brief Holds the number nearest to the integer @p value.
            template <typename Integer, std::enable_if_t<std::is_integral_v<Integer>, int> = 0>
            constexpr Half(Integer value) noexcept : Half(static_cast<float>(value))
            {
            }

            /// @brief Returns the same number with 32 bits.
            [[nodiscard]] constexpr operator float() const noexcept
            {
                return CurrentTarget::widen_half(bits_);
            }

            /// @brief Returns the number unchanged.
            [[nodiscard]] constexpr Half operator+() const noexcept
            {
                return *this;
            }

            /// @brief Returns the number with the other sign.
            [[nodiscard]] constexpr Half operator-() const noexcept
            {
                Half negated = *this;
                negated.bits_ = static_cast<std::uint16_t>(bits_ ^ 0x8000U);
                return negated;
            }

            /// @brief Adds 1.
            constexpr Half& operator++() noexcept
            {
                return *this = *this + Half(1.0F);
            }

            /// @brief Adds 1 and returns the number before.
            constexpr Half operator++(int) noexcept
            {
                const Half before = *this;
                ++*this;
                return before;
            }

            /// @brief Subtracts 1.
            constexpr Half& operator--() noexcept
            {
                return *this = *this - Half(1.0F);
            }

            /// @brief Subtracts 1 and returns the number before.
            constexpr Half operator--(int) noexcept
            {
                const Half before = *this;
                --*this;
                return before;
            }

            SUSHISYCL_HALF_ARITHMETIC(+)
            SUSHISYCL_HALF_ARITHMETIC(-)
            SUSHISYCL_HALF_ARITHMETIC(*)
            SUSHISYCL_HALF_ARITHMETIC(/)
            SUSHISYCL_HALF_COMPARISON(==)
            SUSHISYCL_HALF_COMPARISON(!=)
            SUSHISYCL_HALF_COMPARISON(<)
            SUSHISYCL_HALF_COMPARISON(>)
            SUSHISYCL_HALF_COMPARISON(<=)
            SUSHISYCL_HALF_COMPARISON(>=)

        private:
            std::uint16_t bits_;
    };

#undef SUSHISYCL_HALF_ARITHMETIC
#undef SUSHISYCL_HALF_COMPARISON
} // namespace SushiSYCL::Binary16

namespace SushiSYCL::DeviceMath
{
    using Binary16::Half;

    /// @brief Is the case of 16 bits.
    template <>
    struct FloatFormat<Half> : IeeeFormat<std::uint16_t, 10>
    {
            using Wide = float;
            static constexpr bool K_IS_FLOAT = true;
    };
} // namespace SushiSYCL::DeviceMath

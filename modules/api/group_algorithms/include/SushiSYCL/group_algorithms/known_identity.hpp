/**************************************************************************/
/* known_identity.hpp                                                     */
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
 * @file known_identity.hpp
 * @brief Declares the value that changes nothing under an operator.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/half.hpp>
#include <SushiSYCL/group_algorithms/function_objects.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says whether @p Number is a floating-point number, `half` included.
    template <typename Number>
    inline constexpr bool is_floating_v =
        std::is_floating_point_v<Number> || DeviceMath::is_float_v<Number>;

    /// @brief Says whether @p Number is an integer or a floating-point number.
    template <typename Number>
    inline constexpr bool is_number_v = std::is_integral_v<Number> || is_floating_v<Number>;

    /// @brief Returns the largest number of the integer type @p Number.
    template <typename Number>
    [[nodiscard]] constexpr Number largest_integer() noexcept
    {
        if constexpr (std::is_same_v<Number, bool>)
        {
            return true;
        }
        else
        {
            using Bits = std::make_unsigned_t<Number>;
            constexpr Bits K_ALL = static_cast<Bits>(~Bits{0});
            return static_cast<Number>(std::is_signed_v<Number> ? K_ALL >> 1 : K_ALL);
        }
    }

    /// @brief Returns the number of the integer type @p Number in which every bit is set.
    template <typename Number>
    [[nodiscard]] constexpr Number all_bits() noexcept
    {
        if constexpr (std::is_same_v<Number, bool>)
        {
            return true;
        }
        else
        {
            return static_cast<Number>(~Number(0));
        }
    }

    /// @brief Holds the identity of @p Operation for @p Number, when there is one.
    /// @tparam Number A type that is not const.
    template <typename Operation, typename Number, typename = void>
    struct OperationIdentity
    {
            static constexpr bool K_IS_KNOWN = false;
    };

    /// @brief Is 0 for a sum.
    template <typename Number>
    struct OperationIdentity<Addition, Number, std::enable_if_t<is_number_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE = Number(0);
    };

    /// @brief Is 1 for a product.
    template <typename Number>
    struct OperationIdentity<Multiplication, Number, std::enable_if_t<is_number_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE = Number(1);
    };

    /// @brief Is every bit.
    template <typename Number>
    struct OperationIdentity<Conjunction, Number, std::enable_if_t<std::is_integral_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE = all_bits<Number>();
    };

    /// @brief Is no bit.
    template <typename Number>
    struct OperationIdentity<Disjunction, Number, std::enable_if_t<std::is_integral_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE = Number(0);
    };

    /// @brief Is no bit.
    template <typename Number>
    struct OperationIdentity<ExclusiveDisjunction, Number,
                             std::enable_if_t<std::is_integral_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE = Number(0);
    };

    /// @brief Is true.
    template <>
    struct OperationIdentity<LogicalConjunction, bool>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr bool K_VALUE = true;
    };

    /// @brief Is false.
    template <>
    struct OperationIdentity<LogicalDisjunction, bool>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr bool K_VALUE = false;
    };

    /// @brief Is the largest integer.
    template <typename Number>
    struct OperationIdentity<Smaller, Number, std::enable_if_t<std::is_integral_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE = largest_integer<Number>();
    };

    /// @brief Is infinity.
    template <typename Number>
    struct OperationIdentity<Smaller, Number, std::enable_if_t<is_floating_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE = static_cast<Number>(__builtin_huge_val());
    };

    /// @brief Is the smallest integer.
    template <typename Number>
    struct OperationIdentity<Larger, Number, std::enable_if_t<std::is_integral_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE =
                std::is_signed_v<Number> ? static_cast<Number>(-largest_integer<Number>() - 1)
                                         : Number(0);
    };

    /// @brief Is minus infinity.
    template <typename Number>
    struct OperationIdentity<Larger, Number, std::enable_if_t<is_floating_v<Number>>>
    {
            static constexpr bool K_IS_KNOWN = true;
            static constexpr Number K_VALUE = static_cast<Number>(-__builtin_huge_val());
    };

    /// @brief Is the case of an operator without an operation of SYCL.
    template <typename Operator, typename Number, bool IsFunctionObject>
    struct OperatorIdentity
    {
            static constexpr bool K_IS_KNOWN = false;
    };

    /// @brief Is the case of a function object of SYCL.
    template <typename Operator, typename Number>
    struct OperatorIdentity<Operator, Number, true>
        : OperationIdentity<typename Operator::AppliedOperation, std::remove_cv_t<Number>>
    {
    };

    /// @brief Finds the identity of @p Operator for @p Number.
    template <typename Operator, typename Number>
    using IdentityOf = OperatorIdentity<Operator, Number, is_function_object_v<Operator>>;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Is true when the identity of @p BinaryOperation for @p AccumulatorT is known.
        template <typename BinaryOperation, typename AccumulatorT>
        struct has_known_identity
            : std::bool_constant<SushiSYCL::Api::IdentityOf<std::decay_t<BinaryOperation>,
                                                            AccumulatorT>::K_IS_KNOWN>
        {
        };

        /// @brief Says whether the identity of @p BinaryOperation for @p AccumulatorT is known.
        template <typename BinaryOperation, typename AccumulatorT>
        inline constexpr bool has_known_identity_v =
            has_known_identity<BinaryOperation, AccumulatorT>::value;

        /// @brief Holds the value that changes nothing under @p BinaryOperation.
        /// @tparam AccumulatorT A type for which `has_known_identity_v` holds.
        template <typename BinaryOperation, typename AccumulatorT>
        struct known_identity
        {
                static constexpr std::remove_cv_t<AccumulatorT> value =
                    SushiSYCL::Api::IdentityOf<std::decay_t<BinaryOperation>,
                                               AccumulatorT>::K_VALUE;
        };

        /// @brief Is the value that changes nothing under @p BinaryOperation.
        template <typename BinaryOperation, typename AccumulatorT>
        inline constexpr std::remove_cv_t<AccumulatorT> known_identity_v =
            known_identity<BinaryOperation, AccumulatorT>::value;
    } // namespace sushisycl_v0
} // namespace sycl

/**************************************************************************/
/* operand_values.hpp                                                     */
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
 * @file operand_values.hpp
 * @brief Says which operands a math function takes and what it returns for them.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/half.hpp>
#include <SushiSYCL/vector_types/element_traits.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names what @p Operand holds: a number itself, or the elements of a group.
    template <typename Operand, bool IsGroup = is_group_v<Operand>>
    struct OperandTraits
    {
            using Values = Operand;
            using Element = Operand;
    };

    /// @brief Is the case of a vector, a view or a math array.
    template <typename Operand>
    struct OperandTraits<Operand, true>
    {
            using Values = GroupOf<Operand>;
            using Element = GroupElement<Operand>;
    };

    /// @brief Names the number, vector or math array that @p Operand is or shows.
    template <typename Operand>
    using ValuesOf = typename OperandTraits<Operand>::Values;

    /// @brief Names the type of the numbers of @p Operand.
    template <typename Operand>
    using NumberOf = typename OperandTraits<Operand>::Element;

    /// @brief Says whether the integer functions take @p Number.
    template <typename Number>
    inline constexpr bool is_counted_v =
        std::is_integral_v<Number> && !std::is_same_v<Number, bool>;

    /// @brief Says whether all operands hold the same kind and number of values.
    template <typename First, typename... Others>
    inline constexpr bool are_alike_v = (std::is_same_v<ValuesOf<First>, ValuesOf<Others>> && ...);

    /// @brief Names the values of operands of `float`, `double` or `half`, one or several each.
    template <typename First, typename... Others>
    using FloatValues =
        std::enable_if_t<DeviceMath::is_float_v<NumberOf<First>> && are_alike_v<First, Others...>,
                         ValuesOf<First>>;

    /// @brief Names the values of operands that each hold several floating-point numbers.
    template <typename First, typename... Others>
    using FloatGroup = std::enable_if_t<is_group_v<First>, FloatValues<First, Others...>>;

    /// @brief Names the values of operands that each hold several `float`.
    template <typename First, typename... Others>
    using SingleFloatGroup =
        std::enable_if_t<std::is_same_v<NumberOf<First>, float>, FloatGroup<First, Others...>>;

    /// @brief Names the values of operands of integers, one or several each.
    template <typename First, typename... Others>
    using IntegerValues =
        std::enable_if_t<is_counted_v<NumberOf<First>> && are_alike_v<First, Others...>,
                         ValuesOf<First>>;

    /// @brief Names the values of operands of numbers, one or several each.
    template <typename First, typename... Others>
    using NumberValues = std::enable_if_t<(is_counted_v<NumberOf<First>> ||
                                           DeviceMath::is_float_v<NumberOf<First>>) &&
                                              are_alike_v<First, Others...>,
                                          ValuesOf<First>>;

    /// @brief Names the values of operands that each hold several numbers.
    template <typename First, typename... Others>
    using NumberGroup = std::enable_if_t<is_group_v<First>, NumberValues<First, Others...>>;

    /// @brief Names as many @p Number as @p Operand holds.
    template <typename Operand, typename Number, bool IsGroup = is_group_v<Operand>>
    struct Replaced
    {
            using Type = Number;
    };

    /// @brief Is the case of several.
    template <typename Operand, typename Number>
    struct Replaced<Operand, Number, true>
    {
            using Type = typename ElementTraits<Operand>::template Rebind<Number>;
    };

    /// @brief Names as many @p Number as @p Operand holds.
    template <typename Operand, typename Number>
    using ReplacedBy = typename Replaced<Operand, Number>::Type;
} // namespace SushiSYCL::Api

/**************************************************************************/
/* sorted_values.hpp                                                      */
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
 * @file sorted_values.hpp
 * @brief Declares the types of the properties of a list, sorted by their keys.
 * @author Mustafa Garip
 * @see modules/extension/property_lists/README.md
 */

#pragma once

#include <type_traits>

namespace SushiSYCL::Extension
{
    /// @brief Holds the types of some property values, sorted by the `K_ORDER` of their keys.
    template <typename... Values>
    struct SortedValues
    {
            using Type = SortedValues;
    };

    /// @brief Finds the place of @p Value between the sorted values @p Before and @p After.
    template <typename Value, typename Before, typename After>
    struct PlacedValue;

    /// @brief Puts @p Value at the end.
    template <typename Value, typename... Before>
    struct PlacedValue<Value, SortedValues<Before...>, SortedValues<>>
        : SortedValues<Before..., Value>
    {
    };

    /// @brief Puts @p Value before @p First, or looks on behind it.
    template <typename Value, typename... Before, typename First, typename... Rest>
    struct PlacedValue<Value, SortedValues<Before...>, SortedValues<First, Rest...>>
        : std::conditional_t<
              (Value::key_t::K_ORDER < First::key_t::K_ORDER),
              SortedValues<Before..., Value, First, Rest...>,
              PlacedValue<Value, SortedValues<Before..., First>, SortedValues<Rest...>>>
    {
            static_assert(Value::key_t::K_ORDER != First::key_t::K_ORDER,
                          "A property list holds each property once.");
    };

    /// @brief Sorts @p Values.
    template <typename... Values>
    struct SortValues : SortedValues<>
    {
    };

    /// @brief Sorts the values behind the first one and puts that at its place among them.
    template <typename First, typename... Rest>
    struct SortValues<First, Rest...>
        : PlacedValue<First, SortedValues<>, typename SortValues<Rest...>::Type>
    {
    };
} // namespace SushiSYCL::Extension

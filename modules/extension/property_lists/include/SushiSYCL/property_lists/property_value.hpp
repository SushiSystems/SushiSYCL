/**************************************************************************/
/* property_value.hpp                                                     */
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
 * @file property_value.hpp
 * @brief Declares the value of a property that is known at compile time.
 * @author Mustafa Garip
 * @see modules/extension/property_lists/README.md
 */

#pragma once

#include <type_traits>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /**
             * @brief Holds the parameters of a property in its type.
             *
             * @tparam Key The property: a class with its `property_order` in `K_ORDER`.
             */
            template <typename Key, typename... Parameters>
            struct property_value
            {
                    using key_t = Key;
            };

            /// @brief Is the case of a property with one parameter, given as a type with a `value`.
            template <typename Key, typename Parameter>
            struct property_value<Key, Parameter>
            {
                    using key_t = Key;
                    using value_t = Parameter;

                    /// @brief Is the parameter.
                    static constexpr auto value = Parameter::value;
            };

            /// @brief Returns whether two values of one property have the same parameters.
            template <typename Key, typename... Left, typename... Right>
            [[nodiscard]] constexpr bool operator==(property_value<Key, Left...>,
                                                    property_value<Key, Right...>) noexcept
            {
                return std::is_same_v<property_value<Key, Left...>, property_value<Key, Right...>>;
            }

            /// @brief Returns whether two values of one property have different parameters.
            template <typename Key, typename... Left, typename... Right>
            [[nodiscard]] constexpr bool operator!=(property_value<Key, Left...> left,
                                                    property_value<Key, Right...> right) noexcept
            {
                return !(left == right);
            }

            /// @brief Is true for the value of a property.
            template <typename Candidate>
            struct is_property_value : std::false_type
            {
            };

            /// @brief Is the case of a property known at compile time.
            template <typename Key, typename... Parameters>
            struct is_property_value<property_value<Key, Parameters...>> : std::true_type
            {
            };

            /// @brief Is true for the value of a property.
            template <typename Candidate>
            inline constexpr bool is_property_value_v = is_property_value<Candidate>::value;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

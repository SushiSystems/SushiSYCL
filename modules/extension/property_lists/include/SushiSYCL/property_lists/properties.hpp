/**************************************************************************/
/* properties.hpp                                                         */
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
 * @file properties.hpp
 * @brief Declares the list of properties an extension takes, all known at compile time.
 * @author Mustafa Garip
 * @see modules/extension/property_lists/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/property_lists/property_value.hpp>
#include <SushiSYCL/property_lists/sorted_values.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Derives from every value, so that one can be found by its key.
    template <typename... Values>
    struct EveryValue : Values...
    {
    };

    /// @brief Returns the base of its argument that is the value of the property @p Key.
    template <typename Key, typename... Parameters>
    sycl::ext::oneapi::experimental::property_value<Key, Parameters...>
    value_of(const sycl::ext::oneapi::experimental::property_value<Key, Parameters...>* values);
} // namespace SushiSYCL::Extension

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Holds properties in its type @p Values, the `SortedValues` of them.
            template <typename Values>
            class properties;

            /// @brief Is the list of the properties @p Values.
            template <typename... Values>
            class properties<SushiSYCL::Extension::SortedValues<Values...>>
            {
                public:
                    /// @brief Holds the given properties, in any order.
                    template <typename... Given,
                              std::enable_if_t<
                                  (is_property_value_v<Given> && ...) &&
                                      std::is_same_v<
                                          typename SushiSYCL::Extension::SortValues<Given...>::Type,
                                          SushiSYCL::Extension::SortedValues<Values...>>,
                                  int> = 0>
                    constexpr properties(Given...) noexcept
                    {
                    }

                    /// @brief Returns whether the list holds the property @p Key.
                    template <typename Key>
                    [[nodiscard]] static constexpr bool has_property() noexcept
                    {
                        return (std::is_same_v<Key, typename Values::key_t> || ...);
                    }

                    /// @brief Returns the value of the property @p Key, which the list holds.
                    template <typename Key>
                    [[nodiscard]] static constexpr auto get_property() noexcept
                    {
                        static_assert(has_property<Key>(), "The list does not hold the property.");
                        return decltype(SushiSYCL::Extension::value_of<Key>(
                            static_cast<const SushiSYCL::Extension::EveryValue<Values...>*>(
                                nullptr))){};
                    }
            };

            /// @brief Names the list of the given properties, whatever their order.
            template <typename... Given>
            properties(Given...)
                -> properties<typename SushiSYCL::Extension::SortValues<Given...>::Type>;

            /// @brief Is the type of a list without a property.
            using empty_properties_t = properties<SushiSYCL::Extension::SortedValues<>>;

            /// @brief Is true for a list of properties.
            template <typename Candidate>
            struct is_property_list : std::false_type
            {
            };

            /// @brief Is the case of `properties`.
            template <typename Values>
            struct is_property_list<properties<Values>> : std::true_type
            {
            };

            /// @brief Is true for a list of properties.
            template <typename Candidate>
            inline constexpr bool is_property_list_v = is_property_list<Candidate>::value;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

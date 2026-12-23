/**************************************************************************/
/* property_list.hpp                                                      */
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
 * @file property_list.hpp
 * @brief Declares the list of properties a SYCL object is made with.
 * @author Mustafa Garip
 * @see modules/api/properties/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Is true for a type that is a property; each property specialises it.
        template <typename Property>
        struct is_property : std::false_type
        {
        };

        /// @brief Says whether @p Property is a property.
        template <typename Property>
        inline constexpr bool is_property_v = is_property<Property>::value;

        /// @brief Is true when objects of type @p SyclObject take @p Property.
        template <typename Property, typename SyclObject>
        struct is_property_of : std::false_type
        {
        };

        /// @brief Says whether objects of type @p SyclObject take @p Property.
        template <typename Property, typename SyclObject>
        inline constexpr bool is_property_of_v = is_property_of<Property, SyclObject>::value;

        /// @brief Holds properties of any types, at most one of each.
        class property_list
        {
            public:
                /// @brief Holds @p properties.
                template <typename... Properties,
                          std::enable_if_t<(is_property_v<Properties> && ...), int> = 0>
                property_list(Properties... properties)
                {
                    entries_.reserve(sizeof...(Properties));
                    (entries_.push_back({&typeid(Properties),
                                         std::make_shared<Properties>(std::move(properties))}),
                     ...);
                }

                /// @brief Returns whether the list has a @p Property.
                template <typename Property>
                [[nodiscard]] bool has_property() const noexcept
                {
                    return find(typeid(Property)) != nullptr;
                }

                /// @brief Returns the @p Property of the list.
                /// @pre has_property<Property>()
                template <typename Property>
                [[nodiscard]] Property get_property() const
                {
                    return *static_cast<const Property*>(find(typeid(Property)));
                }

                /// @brief Returns the number of properties.
                [[nodiscard]] std::size_t size() const noexcept
                {
                    return entries_.size();
                }

            private:
                /// @brief Holds one property without its type.
                struct Entry
                {
                        const std::type_info* type;        /**< Names the type. */
                        std::shared_ptr<const void> value; /**< Holds the property. */
                };

                /// @brief Returns the property of @p type, or null without one.
                [[nodiscard]] const void* find(const std::type_info& type) const noexcept
                {
                    for (const Entry& entry : entries_)
                    {
                        if (*entry.type == type)
                        {
                            return entry.value.get();
                        }
                    }
                    return nullptr;
                }

                std::vector<Entry> entries_;
        };
    } // namespace sushisycl_v0
} // namespace sycl

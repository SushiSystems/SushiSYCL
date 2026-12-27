/**************************************************************************/
/* accessor_properties.hpp                                                */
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
 * @file accessor_properties.hpp
 * @brief Declares AccessorProperties, which remembers the properties an accessor was made with.
 * @author Mustafa Garip
 * @see modules/api/accessors/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/access_modes/no_init.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace SushiSYCL::Api
{
    /// @brief Remembers the properties of an accessor; `no_init` is the one an accessor takes.
    class AccessorProperties
    {
        public:
            /// @brief Has no property.
            AccessorProperties() noexcept = default;

            /// @brief Has the property of @p properties an accessor takes.
            explicit AccessorProperties(const sycl::property_list& properties) noexcept
                : has_no_init_(properties.has_property<sycl::property::no_init>())
            {
            }

            /// @brief Returns whether there is a @p Property.
            template <typename Property>
            [[nodiscard]] bool has() const noexcept
            {
                return std::is_same_v<Property, sycl::property::no_init> && has_no_init_;
            }

            /// @brief Returns the @p Property.
            /// @throws sycl::exception with `errc::invalid` without one.
            template <typename Property>
            [[nodiscard]] Property get() const
            {
                if constexpr (std::is_same_v<Property, sycl::property::no_init>)
                {
                    if (has_no_init_)
                    {
                        return Property();
                    }
                }
                throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                      "the accessor was made without the property");
            }

        private:
            bool has_no_init_ = false;
    };
} // namespace SushiSYCL::Api

/**************************************************************************/
/* buffer_properties.hpp                                                  */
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
 * @file buffer_properties.hpp
 * @brief Defines the properties of a buffer.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <type_traits>
#include <utility>

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace property
        {
            namespace buffer
            {
                /// @brief Lets the buffer use the memory of the program as the host's copy, also
                /// when that is `const`.
                class use_host_ptr
                {
                };

                /// @brief Refuses commands on devices outside one context.
                class context_bound
                {
                    public:
                        /// @brief Lets the buffer be used on the devices of @p owner.
                        context_bound(context owner) noexcept : owner_(std::move(owner))
                        {
                        }

                        /// @brief Returns the context.
                        [[nodiscard]] context get_context() const noexcept
                        {
                            return owner_;
                        }

                    private:
                        context owner_;
                };
            } // namespace buffer
        } // namespace property

        /// @brief Is true for the property.
        template <>
        struct is_property<property::buffer::use_host_ptr> : std::true_type
        {
        };

        /// @brief Is true for the property.
        template <>
        struct is_property<property::buffer::context_bound> : std::true_type
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl

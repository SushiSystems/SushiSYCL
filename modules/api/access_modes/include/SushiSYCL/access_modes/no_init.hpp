/**************************************************************************/
/* no_init.hpp                                                            */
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
 * @file no_init.hpp
 * @brief Defines the property of an accessor that needs no earlier data.
 * @author Mustafa Garip
 * @see modules/api/access_modes/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/properties/property_list.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace property
        {
            /// @brief Says that an accessor needs nothing of what the buffer held before.
            class no_init
            {
            };
        } // namespace property

        /// @brief Is the property itself, for the end of an accessor's arguments.
        inline constexpr property::no_init no_init{};

        /// @brief Is true for the property.
        template <>
        struct is_property<property::no_init> : std::true_type
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl

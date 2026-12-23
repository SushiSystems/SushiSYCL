/**************************************************************************/
/* reduction_properties.hpp                                               */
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
 * @file reduction_properties.hpp
 * @brief Declares the property of a reduction.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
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
            namespace reduction
            {
                /// @brief Leaves out what the variable holds before the kernel.
                class initialize_to_identity
                {
                };
            } // namespace reduction
        } // namespace property

        template <>
        struct is_property<property::reduction::initialize_to_identity> : std::true_type
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl

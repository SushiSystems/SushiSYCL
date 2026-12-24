/**************************************************************************/
/* joint_matrix_prefetch.hpp                                              */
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
 * @file joint_matrix_prefetch.hpp
 * @brief Declares the hint that a sub-group will load a matrix.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/index_space/sub_group.hpp>
#include <SushiSYCL/matrix/layout.hpp>
#include <SushiSYCL/property_lists/properties.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::matrix
        {
            /// @brief Says that the sub-group will load @p Rows by @p Columns elements at @p source.
            ///
            /// It is a hint, and no device of SushiSYCL acts on it.
            template <
                std::size_t Rows, std::size_t Columns, typename Group, typename Element,
                typename Properties = empty_properties_t,
                std::enable_if_t<std::is_same_v<Group, sub_group> && is_property_list_v<Properties>,
                                 int> = 0>
            void joint_matrix_prefetch(Group /*group*/, Element* /*source*/, std::size_t /*stride*/,
                                       layout /*order*/, Properties /*properties*/ = {}) noexcept
            {
            }
        } // namespace ext::oneapi::experimental::matrix
    } // namespace sushisycl_v0
} // namespace sycl

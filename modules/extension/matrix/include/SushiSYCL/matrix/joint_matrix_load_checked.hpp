/**************************************************************************/
/* joint_matrix_load_checked.hpp                                          */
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
 * @file joint_matrix_load_checked.hpp
 * @brief Declares Intel's load of a fragment that may reach past the edges of its matrix.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/matrix/joint_matrix.hpp>
#include <SushiSYCL/matrix/layout.hpp>
#include <SushiSYCL/matrix/use.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/target_contract/has_half_products.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::intel::experimental::matrix
        {
            /// @brief Is a matrix of the oneAPI extension.
            template <typename Group, typename Element, oneapi::experimental::matrix::use Use,
                      std::size_t Rows, std::size_t Columns,
                      oneapi::experimental::matrix::layout Layout>
            using joint_matrix = oneapi::experimental::matrix::joint_matrix<Group, Element, Use,
                                                                            Rows, Columns, Layout>;

            /**
             * @brief Loads the fragment at @p row and @p column of a matrix of @p height by
             * @p width, with zeros past its edges.
             *
             * No target of SushiSYCL has the load yet: the call ends the kernel, and does not
             * compile for a target with matrix units, whose loads read whole fragments.
             */
            template <typename Group, typename Element, typename Source,
                      oneapi::experimental::matrix::use Use, std::size_t Rows, std::size_t Columns,
                      oneapi::experimental::matrix::layout Layout, access::address_space Space,
                      access::decorated Decorated,
                      std::enable_if_t<Use != oneapi::experimental::matrix::use::accumulator &&
                                           std::is_same_v<Element, std::remove_const_t<Source>>,
                                       int> = 0>
            void joint_matrix_load_checked(
                Group /*group*/,
                joint_matrix<Group, Element, Use, Rows, Columns, Layout>& /*matrix*/,
                multi_ptr<Source, Space, Decorated> /*source*/, std::size_t /*stride*/,
                std::size_t /*height*/, std::size_t /*width*/, std::size_t /*row*/,
                std::size_t /*column*/)
            {
                static_assert(!SushiSYCL::has_half_products_v<SushiSYCL::CurrentTarget>,
                              "This device loads whole fragments only.");
                SushiSYCL::CurrentTarget::refuse("joint_matrix_load_checked");
            }
        } // namespace ext::intel::experimental::matrix
    } // namespace sushisycl_v0
} // namespace sycl

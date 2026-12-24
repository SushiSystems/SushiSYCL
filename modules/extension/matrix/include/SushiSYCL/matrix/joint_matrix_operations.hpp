/**************************************************************************/
/* joint_matrix_operations.hpp                                            */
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
 * @file joint_matrix_operations.hpp
 * @brief Declares what a sub-group does with its matrices: fill, load, multiply and store.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/matrix/joint_matrix.hpp>
#include <SushiSYCL/matrix/layout.hpp>
#include <SushiSYCL/matrix/use.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::matrix
        {
            /// @brief Gives every element of @p matrix the value @p value.
            template <typename Group, typename Element, use Use, std::size_t Rows,
                      std::size_t Columns, layout Layout, typename Value>
            void joint_matrix_fill(Group /*group*/,
                                   joint_matrix<Group, Element, Use, Rows, Columns, Layout>& matrix,
                                   const Value& value)
            {
                SushiSYCL::Extension::MatrixAccess::fragment_of(matrix).fill(
                    static_cast<Element>(value));
            }

            /// @brief Loads the factor @p matrix from @p source.
            /// @param stride Counts the elements from one line of the layout to the next.
            template <typename Group, typename Element, typename Source, use Use, std::size_t Rows,
                      std::size_t Columns, layout Layout, access::address_space Space,
                      access::decorated Decorated,
                      std::enable_if_t<Use != use::accumulator &&
                                           std::is_same_v<Element, std::remove_const_t<Source>>,
                                       int> = 0>
            void joint_matrix_load(Group /*group*/,
                                   joint_matrix<Group, Element, Use, Rows, Columns, Layout>& matrix,
                                   multi_ptr<Source, Space, Decorated> source, std::size_t stride)
            {
                SushiSYCL::Extension::MatrixAccess::fragment_of(matrix).load(
                    source.get(), static_cast<std::uint32_t>(stride), Layout);
            }

            /// @brief Loads the accumulator @p matrix from @p source, which has the order @p order.
            /// @param stride Counts the elements from one line of the layout to the next.
            template <
                typename Group, typename Element, typename Source, std::size_t Rows,
                std::size_t Columns, access::address_space Space, access::decorated Decorated,
                std::enable_if_t<std::is_same_v<Element, std::remove_const_t<Source>>, int> = 0>
            void joint_matrix_load(Group /*group*/,
                                   joint_matrix<Group, Element, use::accumulator, Rows, Columns,
                                                layout::dynamic>& matrix,
                                   multi_ptr<Source, Space, Decorated> source, std::size_t stride,
                                   layout order)
            {
                SushiSYCL::Extension::MatrixAccess::fragment_of(matrix).load(
                    source.get(), static_cast<std::uint32_t>(stride), order);
            }

            /// @brief Stores the accumulator @p matrix at @p destination in the order @p order.
            /// @param stride Counts the elements from one line of the layout to the next.
            template <typename Group, typename Element, std::size_t Rows, std::size_t Columns,
                      access::address_space Space, access::decorated Decorated>
            void joint_matrix_store(Group /*group*/,
                                    const joint_matrix<Group, Element, use::accumulator, Rows,
                                                       Columns, layout::dynamic>& matrix,
                                    multi_ptr<Element, Space, Decorated> destination,
                                    std::size_t stride, layout order)
            {
                SushiSYCL::Extension::MatrixAccess::fragment_of(matrix).store(
                    destination.get(), static_cast<std::uint32_t>(stride), order);
            }

            /// @brief Sets @p result to `first * second + addend`; it may be the addend itself.
            template <typename Group, typename First, typename Second, typename Sum,
                      std::size_t Rows, std::size_t Depth, std::size_t Columns, layout FirstLayout,
                      layout SecondLayout>
            void joint_matrix_mad(
                Group /*group*/,
                joint_matrix<Group, Sum, use::accumulator, Rows, Columns, layout::dynamic>& result,
                const joint_matrix<Group, First, use::a, Rows, Depth, FirstLayout>& first,
                const joint_matrix<Group, Second, use::b, Depth, Columns, SecondLayout>& second,
                const joint_matrix<Group, Sum, use::accumulator, Rows, Columns, layout::dynamic>&
                    addend)
            {
                using Access = SushiSYCL::Extension::MatrixAccess;
                Access::fragment_of(result).set_product(Access::fragment_of(first),
                                                        Access::fragment_of(second),
                                                        Access::fragment_of(addend));
            }
        } // namespace ext::oneapi::experimental::matrix
    } // namespace sushisycl_v0
} // namespace sycl

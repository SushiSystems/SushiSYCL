/**************************************************************************/
/* joint_matrix.hpp                                                       */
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
 * @file joint_matrix.hpp
 * @brief Declares a matrix that the work-items of a sub-group hold together.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/index_space/sub_group.hpp>
#include <SushiSYCL/matrix/layout.hpp>
#include <SushiSYCL/matrix/matrix_fragment.hpp>
#include <SushiSYCL/matrix/use.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Gives the functions of this module the calling work-item's part of a matrix.
    struct MatrixAccess;
} // namespace SushiSYCL::Extension

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::matrix
        {
            /**
             * @brief Holds a matrix of @p Rows by @p Columns, spread over a sub-group.
             *
             * @tparam Group `sub_group`.
             * @tparam Layout The order the factor has in memory; `dynamic` for an accumulator.
             */
            template <typename Group, typename Element, use Use, std::size_t Rows,
                      std::size_t Columns, layout Layout = layout::dynamic>
            class joint_matrix
            {
                    static_assert(std::is_same_v<Group, sub_group>,
                                  "A joint_matrix belongs to a sub-group.");
                    static_assert((Use == use::accumulator) == (Layout == layout::dynamic),
                                  "A factor has its layout in its type, an accumulator has none.");

                public:
                    /// @brief Leaves the elements without a value.
                    joint_matrix() = default;

                    joint_matrix(const joint_matrix&) = delete;
                    joint_matrix& operator=(const joint_matrix&) = delete;

                private:
                    friend struct SushiSYCL::Extension::MatrixAccess;

                    SushiSYCL::Extension::MatrixFragment<SushiSYCL::CurrentTarget, Element, Use,
                                                         Rows, Columns, Layout>
                        fragment_;
            };
        } // namespace ext::oneapi::experimental::matrix
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Extension
{
    struct MatrixAccess
    {
            /// @brief Returns the calling work-item's part of @p matrix.
            template <typename Matrix>
            [[nodiscard]] static auto& fragment_of(Matrix& matrix) noexcept
            {
                return matrix.fragment_;
            }
    };
} // namespace SushiSYCL::Extension

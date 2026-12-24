/**************************************************************************/
/* matrix_fragment.hpp                                                    */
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
 * @file matrix_fragment.hpp
 * @brief Declares the part of a matrix a work-item holds, on targets with and without matrix units.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/matrix/layout.hpp>
#include <SushiSYCL/matrix/use.hpp>
#include <SushiSYCL/target_contract/has_half_products.hpp>
#include <SushiSYCL/target_contract/matrix_order.hpp>
#include <SushiSYCL/vector_types/bit_cast.hpp>
#include <SushiSYCL/vector_types/half.hpp>

namespace SushiSYCL::Extension
{
    using MatrixLayout = sycl::ext::oneapi::experimental::matrix::layout;
    using MatrixUse = sycl::ext::oneapi::experimental::matrix::use;

    /// @brief Is true for a fragment of @p Rows by @p Columns that @p Target multiplies whole.
    template <typename Target, std::size_t Rows, std::size_t Columns, typename = void>
    inline constexpr bool is_whole_fragment_v = false;

    /// @brief Compares the extents with the target's.
    template <typename Target, std::size_t Rows, std::size_t Columns>
    inline constexpr bool
        is_whole_fragment_v<Target, Rows, Columns, std::enable_if_t<has_half_products_v<Target>>> =
            Rows == Target::K_FRAGMENT_EDGE && Columns == Target::K_FRAGMENT_EDGE;

    /// @brief Is true for the orders a factor may have in its type.
    inline constexpr bool is_factor_layout(MatrixLayout order) noexcept
    {
        return order == MatrixLayout::row_major || order == MatrixLayout::col_major;
    }

    /**
     * @brief Holds a work-item's part of a matrix that @p Target cannot multiply.
     *
     * Its operations end the kernel. On a target with matrix units the type does not compile, since
     * the kernel is then written for units of another shape.
     */
    template <typename Target, typename Element, MatrixUse Use, std::size_t Rows,
              std::size_t Columns, MatrixLayout Layout, typename = void>
    struct MatrixFragment
    {
            static_assert(!has_half_products_v<Target>,
                          "This device has no matrix units for the element, shape and layout.");

            /// @brief Ends the kernel.
            void load(const Element* /*source*/, std::uint32_t /*stride*/, MatrixLayout /*order*/)
            {
                Target::refuse("joint_matrix_load");
            }

            /// @brief Ends the kernel.
            void store(Element* /*destination*/, std::uint32_t /*stride*/,
                       MatrixLayout /*order*/) const
            {
                Target::refuse("joint_matrix_store");
            }

            /// @brief Ends the kernel.
            void fill(Element /*value*/)
            {
                Target::refuse("joint_matrix_fill");
            }

            /// @brief Ends the kernel.
            template <typename First, typename Second>
            void set_product(const First& /*first*/, const Second& /*second*/,
                             const MatrixFragment& /*addend*/)
            {
                Target::refuse("joint_matrix_mad");
            }
    };

    /// @brief Holds a work-item's part of a factor of 16-bit numbers.
    template <typename Target, MatrixUse Use, std::size_t Rows, std::size_t Columns,
              MatrixLayout Layout>
    struct MatrixFragment<
        Target, sycl::half, Use, Rows, Columns, Layout,
        std::enable_if_t<is_whole_fragment_v<Target, Rows, Columns> &&
                         Use != MatrixUse::accumulator && is_factor_layout(Layout)>>
    {
            /// @brief Is the order the matrix had in memory.
            static constexpr MatrixOrder K_ORDER = Layout == MatrixLayout::row_major
                                                       ? MatrixOrder::RowMajor
                                                       : MatrixOrder::ColumnMajor;

            /// @brief Loads the matrix at @p source, whose lines begin @p stride elements apart.
            void load(const sycl::half* source, std::uint32_t stride, MatrixLayout /*order*/)
            {
                if constexpr (Use == MatrixUse::a)
                {
                    Target::template load_first_factor<K_ORDER>(part, source, stride);
                }
                else
                {
                    Target::template load_second_factor<K_ORDER>(part, source, stride);
                }
            }

            /// @brief Gives every element the value @p value.
            void fill(sycl::half value)
            {
                Target::fill_factor(part, sycl::bit_cast<std::uint16_t>(value));
            }

            typename Target::HalfFragment part; /**< Holds the elements. */
    };

    /// @brief Holds a work-item's part of a sum of `float`.
    template <typename Target, std::size_t Rows, std::size_t Columns>
    struct MatrixFragment<Target, float, MatrixUse::accumulator, Rows, Columns,
                          MatrixLayout::dynamic,
                          std::enable_if_t<is_whole_fragment_v<Target, Rows, Columns>>>
    {
            /// @brief Loads the matrix at @p source, whose lines begin @p stride elements apart.
            void load(const float* source, std::uint32_t stride, MatrixLayout order)
            {
                switch (order)
                {
                    case MatrixLayout::row_major:
                        Target::template load_sum<MatrixOrder::RowMajor>(part, source, stride);
                        return;
                    case MatrixLayout::col_major:
                        Target::template load_sum<MatrixOrder::ColumnMajor>(part, source, stride);
                        return;
                    default: Target::refuse("joint_matrix_load of a sum by packed rows");
                }
            }

            /// @brief Stores the matrix at @p destination, as `load` reads it.
            void store(float* destination, std::uint32_t stride, MatrixLayout order) const
            {
                switch (order)
                {
                    case MatrixLayout::row_major:
                        Target::template store_sum<MatrixOrder::RowMajor>(part, destination,
                                                                          stride);
                        return;
                    case MatrixLayout::col_major:
                        Target::template store_sum<MatrixOrder::ColumnMajor>(part, destination,
                                                                             stride);
                        return;
                    default: Target::refuse("joint_matrix_store of a sum by packed rows");
                }
            }

            /// @brief Gives every element the value @p value.
            void fill(float value)
            {
                Target::fill_sum(part, value);
            }

            /// @brief Holds the product of @p first and @p second plus @p addend from now on.
            template <typename First, typename Second>
            void set_product(const First& first, const Second& second, const MatrixFragment& addend)
            {
                Target::template add_product<First::K_ORDER, Second::K_ORDER>(
                    part, first.part, second.part, addend.part);
            }

            typename Target::SumFragment part; /**< Holds the elements. */
    };
} // namespace SushiSYCL::Extension

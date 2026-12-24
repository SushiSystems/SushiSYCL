/**************************************************************************/
/* has_half_products.hpp                                                  */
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
 * @file has_half_products.hpp
 * @brief Asks whether a target multiplies fragments of matrices of 16-bit numbers.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/target_contract/matrix_order.hpp>

namespace SushiSYCL
{
    /**
     * @brief Is true for a target whose sub-groups multiply two matrices of 16-bit numbers and add
     * the product to one of `float`.
     *
     * Each of the three has `K_FRAGMENT_EDGE` rows and columns.
     */
    template <typename Target, typename = void>
    inline constexpr bool has_half_products_v = false;

    /// @brief Asks for the edge, the parts a work-item holds and what a sub-group does with them.
    template <typename Target>
    inline constexpr bool has_half_products_v<
        Target,
        std::void_t<
            decltype(Target::K_FRAGMENT_EDGE), typename Target::HalfFragment,
            typename Target::SumFragment,
            decltype(Target::template load_first_factor<MatrixOrder::RowMajor>(
                *static_cast<typename Target::HalfFragment*>(nullptr),
                static_cast<const void*>(nullptr), std::uint32_t{})),
            decltype(Target::template load_second_factor<MatrixOrder::RowMajor>(
                *static_cast<typename Target::HalfFragment*>(nullptr),
                static_cast<const void*>(nullptr), std::uint32_t{})),
            decltype(Target::fill_factor(*static_cast<typename Target::HalfFragment*>(nullptr),
                                         std::uint16_t{})),
            decltype(Target::template load_sum<MatrixOrder::RowMajor>(
                *static_cast<typename Target::SumFragment*>(nullptr),
                static_cast<const float*>(nullptr), std::uint32_t{})),
            decltype(Target::template store_sum<MatrixOrder::RowMajor>(
                *static_cast<const typename Target::SumFragment*>(nullptr),
                static_cast<float*>(nullptr), std::uint32_t{})),
            decltype(Target::fill_sum(*static_cast<typename Target::SumFragment*>(nullptr), 0.0F)),
            decltype(Target::template add_product<MatrixOrder::RowMajor, MatrixOrder::ColumnMajor>(
                *static_cast<typename Target::SumFragment*>(nullptr),
                *static_cast<const typename Target::HalfFragment*>(nullptr),
                *static_cast<const typename Target::HalfFragment*>(nullptr),
                *static_cast<const typename Target::SumFragment*>(nullptr)))>> =
        std::is_same_v<decltype(Target::K_FRAGMENT_EDGE), const std::size_t>;
} // namespace SushiSYCL

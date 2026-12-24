/**************************************************************************/
/* compile_has_half_products.cpp                                          */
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
 * @file compile_has_half_products.cpp
 * @brief Checks which types count as targets that multiply fragments of matrices.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/has_half_products.hpp>

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_contract/matrix_order.hpp>

/// @brief Holds the targets, whose templates nobody calls, outside an unnamed namespace.
namespace HalfProductsChecks
{
    using SushiSYCL::MatrixOrder;

    /// @brief Supplies everything but the product.
    struct WithoutProduct
    {
            static constexpr std::size_t K_FRAGMENT_EDGE = 4;

            struct HalfFragment
            {
            };

            struct SumFragment
            {
            };

            template <MatrixOrder Order>
            static void load_first_factor(HalfFragment& factor, const void* source,
                                          std::uint32_t stride);

            template <MatrixOrder Order>
            static void load_second_factor(HalfFragment& factor, const void* source,
                                           std::uint32_t stride);

            static void fill_factor(HalfFragment& factor, std::uint16_t bits);

            template <MatrixOrder Order>
            static void load_sum(SumFragment& sum, const float* source, std::uint32_t stride);

            template <MatrixOrder Order>
            static void store_sum(const SumFragment& sum, float* destination, std::uint32_t stride);

            static void fill_sum(SumFragment& sum, float value);
    };

    /// @brief Supplies everything.
    struct Complete : WithoutProduct
    {
            template <MatrixOrder FirstOrder, MatrixOrder SecondOrder>
            static void add_product(SumFragment& result, const HalfFragment& first,
                                    const HalfFragment& second, const SumFragment& addend);
    };
} // namespace HalfProductsChecks

static_assert(SushiSYCL::has_half_products_v<HalfProductsChecks::Complete>);
static_assert(!SushiSYCL::has_half_products_v<HalfProductsChecks::WithoutProduct>);
static_assert(!SushiSYCL::has_half_products_v<int>);

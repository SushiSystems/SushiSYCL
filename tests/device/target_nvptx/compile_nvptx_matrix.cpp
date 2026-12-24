/**************************************************************************/
/* compile_nvptx_matrix.cpp                                               */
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
 * @file compile_nvptx_matrix.cpp
 * @brief Compiles the products of matrix fragments for an NVIDIA GPU.
 * @author Mustafa Garip
 * @see tests/device/target_nvptx/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_nvptx/nvptx_matrix.hpp>

#include <cstdint>

#include <SushiSYCL/target_contract/has_half_products.hpp>
#include <SushiSYCL/target_contract/matrix_order.hpp>

using Target = SushiSYCL::TargetNvptx::NvptxMatrix;

static_assert(SushiSYCL::has_half_products_v<Target>);

/// @brief Adds one product of factors in the orders @p First and @p Second to @p sums.
template <SushiSYCL::MatrixOrder First, SushiSYCL::MatrixOrder Second>
__attribute__((sycl_device)) void use_product(const std::uint16_t* factors, float* sums,
                                              std::uint32_t stride)
{
    Target::HalfFragment first;
    Target::HalfFragment second;
    Target::SumFragment sum;
    Target::load_first_factor<First>(first, factors, stride);
    Target::load_second_factor<Second>(second, factors + 256, stride);
    Target::load_sum<First>(sum, sums, stride);
    Target::add_product<First, Second>(sum, first, second, sum);
    Target::store_sum<Second>(sum, sums, stride);
}

/// @brief Uses every order and the two fills.
__attribute__((sycl_device)) void use_matrix(const std::uint16_t* factors, float* sums,
                                             std::uint32_t stride)
{
    using SushiSYCL::MatrixOrder;
    use_product<MatrixOrder::RowMajor, MatrixOrder::RowMajor>(factors, sums, stride);
    use_product<MatrixOrder::RowMajor, MatrixOrder::ColumnMajor>(factors, sums, stride);
    use_product<MatrixOrder::ColumnMajor, MatrixOrder::RowMajor>(factors, sums, stride);
    use_product<MatrixOrder::ColumnMajor, MatrixOrder::ColumnMajor>(factors, sums, stride);
    Target::HalfFragment ones;
    Target::SumFragment zeros;
    Target::fill_factor(ones, 0x3C00);
    Target::fill_sum(zeros, 0.0F);
    Target::add_product<MatrixOrder::RowMajor, MatrixOrder::RowMajor>(zeros, ones, ones, zeros);
    Target::store_sum<MatrixOrder::RowMajor>(zeros, sums, 16);
}

#endif

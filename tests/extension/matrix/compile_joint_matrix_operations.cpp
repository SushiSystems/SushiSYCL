/**************************************************************************/
/* compile_joint_matrix_operations.cpp                                    */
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
 * @file compile_joint_matrix_operations.cpp
 * @brief Compiles a product of two halves into a sum, as a kernel of every target calls it.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <SushiSYCL/matrix/joint_matrix_operations.hpp>

#include <cstddef>

#include <SushiSYCL/index_space/sub_group.hpp>
#include <SushiSYCL/matrix/joint_matrix.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/vector_types/half.hpp>

namespace matrix = sycl::ext::oneapi::experimental::matrix;

using sycl::access::address_space;
using sycl::access::decorated;

/// @brief Is a factor of 16 by 16 halves in the order @p Layout.
template <matrix::use Use, matrix::layout Layout>
using Factor = matrix::joint_matrix<sycl::sub_group, sycl::half, Use, 16, 16, Layout>;

/// @brief Adds one product to the sums and stores them where they came from.
void add_product(sycl::sub_group group, const sycl::half* first, sycl::half* second, float* sums,
                 std::size_t stride)
{
    matrix::joint_matrix<sycl::sub_group, float, matrix::use::accumulator, 16, 16> sum;
    matrix::joint_matrix<sycl::sub_group, float, matrix::use::accumulator, 16, 16> zeros;
    Factor<matrix::use::a, matrix::layout::row_major> left;
    Factor<matrix::use::b, matrix::layout::col_major> right;
    const auto sums_pointer =
        sycl::address_space_cast<address_space::global_space, decorated::no>(sums);

    joint_matrix_fill(group, zeros, 0.0F);
    joint_matrix_fill(group, left, sycl::half(1.0F));
    joint_matrix_load(group, left,
                      sycl::address_space_cast<address_space::local_space, decorated::no>(first),
                      stride);
    joint_matrix_load(group, right,
                      sycl::address_space_cast<address_space::global_space, decorated::yes>(second),
                      stride);
    joint_matrix_load(group, sum, sums_pointer, stride, matrix::layout::row_major);
    joint_matrix_mad(group, sum, left, right, sum);
    joint_matrix_mad(group, zeros, left, right, sum);
    joint_matrix_store(group, zeros, sums_pointer, stride, matrix::layout::col_major);
}

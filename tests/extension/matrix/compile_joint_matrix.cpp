/**************************************************************************/
/* compile_joint_matrix.cpp                                               */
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
 * @file compile_joint_matrix.cpp
 * @brief Checks how a matrix of a sub-group may be made and that it is never copied.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <SushiSYCL/matrix/joint_matrix.hpp>

#include <type_traits>

#include <SushiSYCL/index_space/sub_group.hpp>
#include <SushiSYCL/vector_types/half.hpp>

namespace matrix = sycl::ext::oneapi::experimental::matrix;

using Sum = matrix::joint_matrix<sycl::sub_group, float, matrix::use::accumulator, 16, 16>;
using Factor = matrix::joint_matrix<sycl::sub_group, sycl::half, matrix::use::a, 16, 16,
                                    matrix::layout::row_major>;

/// @brief Holds matrices as a kernel does that computes a block of them.
struct Block
{
        Sum sums[2][3]; /**< Holds the block. */
};

static_assert(std::is_default_constructible_v<Block>);
static_assert(std::is_default_constructible_v<Factor>);
static_assert(!std::is_copy_constructible_v<Sum> && !std::is_copy_assignable_v<Sum>);
static_assert(!std::is_copy_constructible_v<Factor> && !std::is_move_constructible_v<Factor>);

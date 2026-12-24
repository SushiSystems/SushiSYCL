/**************************************************************************/
/* compile_joint_matrix_load_checked.cpp                                  */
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
 * @file compile_joint_matrix_load_checked.cpp
 * @brief Compiles Intel's checked load, whose fragments no target of SushiSYCL reads yet.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <SushiSYCL/matrix/joint_matrix_load_checked.hpp>

#include <SushiSYCL/index_space/sub_group.hpp>
#include <SushiSYCL/matrix/joint_matrix.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/vector_types/half.hpp>

namespace matrix = sycl::ext::oneapi::experimental::matrix;

/// @brief Loads a fragment of 8 by 16 elements at the lower right edge of a matrix.
void load_fragment(sycl::sub_group group, const sycl::half* source)
{
    matrix::joint_matrix<sycl::sub_group, sycl::half, matrix::use::a, 8, 16,
                         matrix::layout::row_major>
        fragment;
    sycl::ext::intel::experimental::matrix::joint_matrix_load_checked(
        group, fragment,
        sycl::address_space_cast<sycl::access::address_space::global_space,
                                 sycl::access::decorated::no>(source),
        64, 100, 60, 96, 48);
}

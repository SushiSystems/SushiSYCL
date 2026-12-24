/**************************************************************************/
/* compile_joint_matrix_prefetch.cpp                                      */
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
 * @file compile_joint_matrix_prefetch.cpp
 * @brief Compiles the hint with and without a property list.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <SushiSYCL/matrix/joint_matrix_prefetch.hpp>

#include <SushiSYCL/index_space/sub_group.hpp>
#include <SushiSYCL/matrix/layout.hpp>
#include <SushiSYCL/matrix/prefetch_hints.hpp>
#include <SushiSYCL/property_lists/properties.hpp>
#include <SushiSYCL/vector_types/half.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

/// @brief Asks for 8 by 16 elements twice.
void prefetch(sycl::sub_group group, const sycl::half* source)
{
    using experimental::matrix::layout;
    experimental::matrix::joint_matrix_prefetch<8, 16>(group, source, 64, layout::row_major);
    experimental::matrix::joint_matrix_prefetch<8, 16>(
        group, source, 64, layout::row_major,
        experimental::properties{experimental::prefetch_hint_L1});
}

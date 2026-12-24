/**************************************************************************/
/* compile_matrix_type.cpp                                                */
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
 * @file compile_matrix_type.cpp
 * @brief Checks that the element types follow the order of the specification.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <SushiSYCL/matrix/matrix_type.hpp>

using sycl::ext::oneapi::experimental::matrix::matrix_type;

static_assert(static_cast<int>(matrix_type::bf16) == 0);
static_assert(static_cast<int>(matrix_type::fp16) == 1);
static_assert(static_cast<int>(matrix_type::fp32) == 3);
static_assert(static_cast<int>(matrix_type::uint64) == 12);

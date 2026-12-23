/**************************************************************************/
/* compile_linear_index.cpp                                               */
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
 * @file compile_linear_index.cpp
 * @brief Checks the number of a place within its range.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/linear_index.hpp>

using SushiSYCL::Api::linear_index;

static_assert(linear_index(sycl::id<1>(7), sycl::range<1>(9)) == 7);
static_assert(linear_index(sycl::id<2>(2, 3), sycl::range<2>(5, 10)) == 23);
static_assert(linear_index(sycl::id<3>(1, 2, 3), sycl::range<3>(2, 3, 4)) == 23);

/**************************************************************************/
/* compile_contiguous_block.cpp                                           */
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
 * @file compile_contiguous_block.cpp
 * @brief Checks at compile time which blocks lie side by side.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/contiguous_block.hpp>

using SushiSYCL::Api::is_contiguous_block;
using sycl::range;

static_assert(is_contiguous_block(range<1>(3), range<1>(9)));
static_assert(is_contiguous_block(range<2>(2, 5), range<2>(4, 5)));
static_assert(is_contiguous_block(range<2>(1, 3), range<2>(4, 5)));
static_assert(!is_contiguous_block(range<2>(2, 3), range<2>(4, 5)));
static_assert(!is_contiguous_block(range<2>(4, 1), range<2>(4, 5)));
static_assert(is_contiguous_block(range<3>(1, 2, 5), range<3>(3, 4, 5)));
static_assert(!is_contiguous_block(range<3>(2, 1, 5), range<3>(3, 4, 5)));
static_assert(is_contiguous_block(range<3>(2, 0, 3), range<3>(3, 4, 5)));

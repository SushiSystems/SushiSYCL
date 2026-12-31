/**************************************************************************/
/* compile_range_of.cpp                                                   */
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
 * @file compile_range_of.cpp
 * @brief Checks that a range takes the last entries of a size.
 * @author Mustafa Garip
 * @see tests/api/item_shapes/README.md
 */

#include <SushiSYCL/item_shapes/range_of.hpp>

using SushiSYCL::Api::range_of;

static_assert(range_of<1>({{1, 1, 7}}) == sycl::range<1>(7));
static_assert(range_of<2>({{1, 4, 10}}) == sycl::range<2>(4, 10));
static_assert(range_of<3>({{2, 4, 10}}) == sycl::range<3>(2, 4, 10));

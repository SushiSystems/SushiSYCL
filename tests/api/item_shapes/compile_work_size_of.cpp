/**************************************************************************/
/* compile_work_size_of.cpp                                               */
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
 * @file compile_work_size_of.cpp
 * @brief Checks the size of a launch over a range.
 * @author Mustafa Garip
 * @see tests/api/item_shapes/README.md
 */

#include <SushiSYCL/item_shapes/work_size_of.hpp>

using SushiSYCL::Api::work_size_of;

static_assert(work_size_of(sycl::range<1>(5)).counts[0] == 1);
static_assert(work_size_of(sycl::range<1>(5)).counts[2] == 5);
static_assert(work_size_of(sycl::range<3>(2, 3, 4)).counts[0] == 2);
static_assert(work_size_of(sycl::range<3>(2, 3, 4)).counts[1] == 3);

/**************************************************************************/
/* compile_uniform_range.cpp                                              */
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
 * @file compile_uniform_range.cpp
 * @brief Checks at compile time ranges whose dimensions are alike.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/uniform_range.hpp>

using SushiSYCL::Api::uniform_range;

static_assert(uniform_range<1>(4) == sycl::range<1>(4));
static_assert(uniform_range<2>(0) == sycl::range<2>(0, 0));
static_assert(uniform_range<3>(2) == sycl::range<3>(2, 2, 2));

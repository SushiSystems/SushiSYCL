/**************************************************************************/
/* compile_reducer.cpp                                                    */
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
 * @file compile_reducer.cpp
 * @brief Checks the member types of a reducer.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/reducer.hpp>

#include <type_traits>

#include <SushiSYCL/reduction/identity_source.hpp>

using Sum = sycl::reducer<float, sycl::plus<>, 0, SushiSYCL::Api::NoIdentity<float>>;

static_assert(std::is_same_v<Sum::value_type, float>);
static_assert(std::is_same_v<Sum::binary_operation, sycl::plus<>>);
static_assert(Sum::dimensions == 0);
static_assert(!std::is_copy_constructible_v<Sum>);

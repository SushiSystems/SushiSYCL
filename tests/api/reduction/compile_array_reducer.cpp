/**************************************************************************/
/* compile_array_reducer.cpp                                              */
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
 * @file compile_array_reducer.cpp
 * @brief Checks the member types of the reducer of an array and of the ones it gives.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/array_reducer.hpp>

#include <type_traits>
#include <utility>

#include <SushiSYCL/reduction/identity_source.hpp>

using NoSource = SushiSYCL::Api::NoIdentity<float>;
using SumsReducer = sycl::reducer<float, sycl::plus<>, 1, NoSource>;
using Sum = sycl::reducer<float, sycl::plus<>, 0, NoSource>;

static_assert(std::is_same_v<SumsReducer::value_type, float>);
static_assert(std::is_same_v<SumsReducer::binary_operation, sycl::plus<>>);
static_assert(SumsReducer::dimensions == 1);
static_assert(!std::is_copy_constructible_v<SumsReducer>);
static_assert(std::is_same_v<decltype(std::declval<SumsReducer&>()[0]), Sum>);
static_assert(std::is_same_v<decltype(std::declval<SumsReducer&>()[0] += 1.0F), Sum&>);

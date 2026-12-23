/**************************************************************************/
/* compile_function_objects.cpp                                           */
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
 * @file compile_function_objects.cpp
 * @brief Checks what each operator returns.
 * @author Mustafa Garip
 * @see tests/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/function_objects.hpp>

#include <type_traits>

static_assert(sycl::plus<>()(2, 3) == 5 && sycl::plus<int>()(2, 3) == 5);
static_assert(sycl::multiplies<>()(2, 3) == 6);
static_assert(sycl::bit_and<>()(6U, 3U) == 2U);
static_assert(sycl::bit_or<>()(6U, 3U) == 7U);
static_assert(sycl::bit_xor<>()(6U, 3U) == 5U);
static_assert(sycl::logical_and<>()(true, true) && !sycl::logical_and<>()(true, false));
static_assert(sycl::logical_or<>()(true, false) && !sycl::logical_or<>()(false, false));
static_assert(sycl::minimum<>()(2, 3) == 2 && sycl::minimum<int>()(3, 2) == 2);
static_assert(sycl::maximum<>()(2, 3) == 3 && sycl::maximum<float>()(3.0F, 2.0F) == 3.0F);

static_assert(std::is_same_v<decltype(sycl::plus<short>()(short{1}, short{2})), short>);
static_assert(std::is_same_v<decltype(sycl::plus<>()(1, 2.5)), double>);
static_assert(SushiSYCL::Api::is_function_object_v<sycl::plus<>>);
static_assert(!SushiSYCL::Api::is_function_object_v<int>);

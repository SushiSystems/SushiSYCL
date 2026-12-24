/**************************************************************************/
/* compile_launch_config.cpp                                              */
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
 * @file compile_launch_config.cpp
 * @brief Checks what a launch configuration holds and takes.
 * @author Mustafa Garip
 * @see tests/extension/enqueue_functions/README.md
 */

#include <SushiSYCL/enqueue_functions/launch_config.hpp>

#include <type_traits>

namespace experimental = sycl::ext::oneapi::experimental;

static_assert(std::is_same_v<decltype(experimental::launch_config(sycl::range<2>(3, 4))),
                             experimental::launch_config<sycl::range<2>>>);
static_assert(SushiSYCL::Extension::is_launch_range_v<sycl::nd_range<3>>);
static_assert(!SushiSYCL::Extension::is_launch_range_v<int>);
static_assert(std::is_constructible_v<experimental::launch_config<sycl::nd_range<1>>,
                                      sycl::nd_range<1>, experimental::empty_properties_t>);

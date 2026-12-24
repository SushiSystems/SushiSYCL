/**************************************************************************/
/* compile_enqueue_functions.cpp                                          */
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
 * @file compile_enqueue_functions.cpp
 * @brief Checks that the path of the extension declares its functions.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/ext/oneapi/experimental/enqueue_functions.hpp>

#include <type_traits>
#include <vector>

namespace experimental = sycl::ext::oneapi::experimental;

/// @brief Uses one function of each kind.
void give_commands(sycl::queue& queue, int* numbers, const std::vector<sycl::event>& earlier)
{
    experimental::partial_barrier(queue, earlier);
    experimental::fill(queue, numbers, 1, 16);
    experimental::submit(queue,
                         [](sycl::handler& group)
                         {
                             experimental::barrier(group);
                         });
}

static_assert(std::is_class_v<experimental::launch_config<sycl::range<1>>>);

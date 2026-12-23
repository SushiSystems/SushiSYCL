/**************************************************************************/
/* compile_buffer_allocator.cpp                                           */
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
 * @file compile_buffer_allocator.cpp
 * @brief Checks at compile time which types allocate for a buffer.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/buffer_allocator.hpp>

#include <memory>
#include <type_traits>
#include <vector>

using SushiSYCL::Api::is_allocator_v;

static_assert(std::is_same_v<sycl::buffer_allocator<int>, std::allocator<int>>);
static_assert(is_allocator_v<std::allocator<float>>);
static_assert(!is_allocator_v<int> && !is_allocator_v<std::vector<int>>);

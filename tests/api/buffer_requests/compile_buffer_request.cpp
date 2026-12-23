/**************************************************************************/
/* compile_buffer_request.cpp                                             */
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
 * @file compile_buffer_request.cpp
 * @brief Checks at compile time that a program and the library agree on requests.
 * @author Mustafa Garip
 * @see tests/api/buffer_requests/README.md
 */

#include <SushiSYCL/buffer_requests/buffer_request.hpp>

#include <type_traits>

using namespace SushiSYCL::Api;

static_assert(std::is_standard_layout_v<BufferRequest>);
static_assert(std::is_trivially_copyable_v<BufferRequest>);
static_assert(BufferRequest{}.host_data == nullptr && BufferRequest{}.read_only == nullptr);
static_assert(!BufferRequest{}.is_memory_lent);

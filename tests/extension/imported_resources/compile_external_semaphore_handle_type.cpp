/**************************************************************************/
/* compile_external_semaphore_handle_type.cpp                             */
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
 * @file compile_external_semaphore_handle_type.cpp
 * @brief Checks which kinds of semaphores count.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/external_semaphore_handle_type.hpp>

using SushiSYCL::Api::counts;
using sycl::ext::oneapi::experimental::external_semaphore_handle_type;

static_assert(static_cast<int>(external_semaphore_handle_type::opaque_fd) == 0);
static_assert(static_cast<int>(external_semaphore_handle_type::win32_nt_dx11_fence) == 5);
static_assert(!counts(external_semaphore_handle_type::opaque_fd));
static_assert(!counts(external_semaphore_handle_type::win32_nt_handle));
static_assert(counts(external_semaphore_handle_type::win32_nt_dx12_fence));
static_assert(counts(external_semaphore_handle_type::timeline_fd));
static_assert(counts(external_semaphore_handle_type::timeline_win32_nt_handle));
static_assert(counts(external_semaphore_handle_type::win32_nt_dx11_fence));

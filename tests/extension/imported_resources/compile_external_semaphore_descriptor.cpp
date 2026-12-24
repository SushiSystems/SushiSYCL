/**************************************************************************/
/* compile_external_semaphore_descriptor.cpp                              */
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
 * @file compile_external_semaphore_descriptor.cpp
 * @brief Checks how a program describes a semaphore.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/external_semaphore_descriptor.hpp>

#include <SushiSYCL/imported_resources/resource_handles.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

/// @brief Describes a semaphore by a file descriptor.
constexpr experimental::external_semaphore_descriptor<experimental::resource_fd> K_DESCRIPTION{
    {5}, experimental::external_semaphore_handle_type::timeline_fd};

static_assert(K_DESCRIPTION.external_resource.file_descriptor == 5);
static_assert(K_DESCRIPTION.handle_type ==
              experimental::external_semaphore_handle_type::timeline_fd);

/**************************************************************************/
/* compile_memory_scope.cpp                                               */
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
 * @file compile_memory_scope.cpp
 * @brief Checks that the memory scopes cast to those of the targets.
 * @author Mustafa Garip
 * @see tests/api/atomics/README.md
 */

#include <SushiSYCL/atomics/memory_scope.hpp>

#include <SushiSYCL/target_contract/memory_order.hpp>

using SushiSYCL::MemoryScope;

static_assert(static_cast<MemoryScope>(sycl::memory_scope_work_item) == MemoryScope::WorkItem);
static_assert(static_cast<MemoryScope>(sycl::memory_scope_sub_group) == MemoryScope::SubGroup);
static_assert(static_cast<MemoryScope>(sycl::memory_scope_work_group) == MemoryScope::WorkGroup);
static_assert(static_cast<MemoryScope>(sycl::memory_scope_device) == MemoryScope::Device);
static_assert(static_cast<MemoryScope>(sycl::memory_scope_system) == MemoryScope::System);

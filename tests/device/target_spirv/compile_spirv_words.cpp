/**************************************************************************/
/* compile_spirv_words.cpp                                                */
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
 * @file compile_spirv_words.cpp
 * @brief Checks the numbers of scopes and orders against SPIR-V 1.6, 3.27 and 3.25.
 * @author Mustafa Garip
 * @see tests/device/target_spirv/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_spirv/spirv_words.hpp>

#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

using SushiSYCL::MemoryOrder;
using SushiSYCL::MemoryScope;
using SushiSYCL::TargetSpirv::spirv_scope;
using SushiSYCL::TargetSpirv::spirv_semantics;

static_assert(spirv_scope(MemoryScope::System) == 0 && spirv_scope(MemoryScope::Device) == 1);
static_assert(spirv_scope(MemoryScope::WorkGroup) == 2 && spirv_scope(MemoryScope::SubGroup) == 3);
static_assert(spirv_scope(MemoryScope::WorkItem) == 4);
static_assert(spirv_scope(SushiSYCL::GroupScope::WorkGroup) == 2);
static_assert(spirv_scope(SushiSYCL::GroupScope::SubGroup) == 3);
static_assert(spirv_semantics(MemoryOrder::Relaxed) == 0);
static_assert(spirv_semantics(MemoryOrder::Acquire) == (0x002 | 0x080 | 0x100 | 0x200));
static_assert(spirv_semantics(MemoryOrder::Release) == (0x004 | 0x080 | 0x100 | 0x200));
static_assert(spirv_semantics(MemoryOrder::AcquireRelease) == (0x008 | 0x080 | 0x100 | 0x200));
static_assert(spirv_semantics(MemoryOrder::Sequential) == (0x010 | 0x080 | 0x100 | 0x200));

#endif

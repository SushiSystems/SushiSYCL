/**************************************************************************/
/* compile_scoped_operations.cpp                                          */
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
 * @file compile_scoped_operations.cpp
 * @brief Checks clang's numbers for orders and scopes against the ones the compiler defines.
 * @author Mustafa Garip
 * @see tests/device/gpu_builtins/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/gpu_builtins/scoped_operations.hpp>

#include <SushiSYCL/target_contract/memory_order.hpp>

using SushiSYCL::MemoryOrder;
using SushiSYCL::MemoryScope;
using SushiSYCL::GpuBuiltins::native_order;
using SushiSYCL::GpuBuiltins::native_scope;

static_assert(native_order(MemoryOrder::Relaxed) == __ATOMIC_RELAXED);
static_assert(native_order(MemoryOrder::Acquire) == __ATOMIC_ACQUIRE);
static_assert(native_order(MemoryOrder::Release) == __ATOMIC_RELEASE);
static_assert(native_order(MemoryOrder::AcquireRelease) == __ATOMIC_ACQ_REL);
static_assert(native_order(MemoryOrder::Sequential) == __ATOMIC_SEQ_CST);
static_assert(native_scope(MemoryScope::WorkItem) == __MEMORY_SCOPE_SINGLE);
static_assert(native_scope(MemoryScope::SubGroup) == __MEMORY_SCOPE_WVFRNT);
static_assert(native_scope(MemoryScope::WorkGroup) == __MEMORY_SCOPE_WRKGRP);
static_assert(native_scope(MemoryScope::Device) == __MEMORY_SCOPE_DEVICE);
static_assert(native_scope(MemoryScope::System) == __MEMORY_SCOPE_SYSTEM);

#endif

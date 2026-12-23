/**************************************************************************/
/* compile_memory_order.cpp                                               */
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
 * @file compile_memory_order.cpp
 * @brief Checks that the memory orders cast to those of the targets.
 * @author Mustafa Garip
 * @see tests/api/atomics/README.md
 */

#include <SushiSYCL/atomics/memory_order.hpp>

#include <SushiSYCL/target_contract/memory_order.hpp>

using SushiSYCL::MemoryOrder;

static_assert(static_cast<MemoryOrder>(sycl::memory_order_relaxed) == MemoryOrder::Relaxed);
static_assert(static_cast<MemoryOrder>(sycl::memory_order_acquire) == MemoryOrder::Acquire);
static_assert(static_cast<MemoryOrder>(sycl::memory_order_release) == MemoryOrder::Release);
static_assert(static_cast<MemoryOrder>(sycl::memory_order_acq_rel) == MemoryOrder::AcquireRelease);
static_assert(static_cast<MemoryOrder>(sycl::memory_order_seq_cst) == MemoryOrder::Sequential);

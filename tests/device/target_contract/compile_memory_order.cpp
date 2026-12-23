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
 * @brief Checks that a wider memory scope compares greater.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/memory_order.hpp>

using SushiSYCL::MemoryOrder;
using SushiSYCL::MemoryScope;

static_assert(MemoryScope::WorkItem < MemoryScope::SubGroup);
static_assert(MemoryScope::SubGroup < MemoryScope::WorkGroup);
static_assert(MemoryScope::WorkGroup < MemoryScope::Device);
static_assert(MemoryScope::Device < MemoryScope::System);
static_assert(MemoryOrder() == MemoryOrder::Relaxed);

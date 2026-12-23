/**************************************************************************/
/* compile_kernel_slot.cpp                                                */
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
 * @file compile_kernel_slot.cpp
 * @brief Checks at compile time that a binary and the library agree on a slot's bytes.
 * @author Mustafa Garip
 * @see tests/runtime/kernel_slots/README.md
 */

#include <SushiSYCL/kernel_slots/kernel_slot.hpp>

#include <type_traits>

using SushiSYCL::Runtime::KernelSlot;

static_assert(std::is_standard_layout_v<KernelSlot>);
static_assert(std::is_trivially_copyable_v<KernelSlot>);
static_assert(sizeof(KernelSlot) == (3 + KernelSlot::K_DEVICES) * sizeof(void*));
static_assert(KernelSlot{}.handles[KernelSlot::K_DEVICES - 1] == nullptr);

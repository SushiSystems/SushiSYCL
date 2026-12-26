/**************************************************************************/
/* spirv_instructions.hpp                                                 */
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
 * @file spirv_instructions.hpp
 * @brief Declares the functions whose calls `llvm-spirv` turns into instructions of SPIR-V.
 * @author Mustafa Garip
 * @see modules/device/target_spirv/README.md
 */

#pragma once

#include <cstdint>

/// @brief Declares @p name, which changes the object by a value and returns what it held.
#define SUSHISYCL_SPIRV_ATOMIC(name)                                                               \
    template <typename Object, typename Value>                                                     \
    extern __attribute__((sycl_device)) Value name(Object* object, int scope, int semantics,       \
                                                   Value value) noexcept;

SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicAnd)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicExchange)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicFAddEXT)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicIAdd)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicOr)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicSMax)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicSMin)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicUMax)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicUMin)
SUSHISYCL_SPIRV_ATOMIC(__spirv_AtomicXor)

#undef SUSHISYCL_SPIRV_ATOMIC

/// @brief Returns what the object holds.
template <typename Value, typename Object>
extern __attribute__((sycl_device)) Value __spirv_AtomicLoad(Object* object, int scope,
                                                             int semantics) noexcept;

/// @brief Gives the object the value @p value.
template <typename Object, typename Value>
extern __attribute__((sycl_device)) void
__spirv_AtomicStore(Object* object, int scope, int semantics, Value value) noexcept;

/// @brief Gives the object the value @p desired if it holds @p expected.
/// @return What the object held.
template <typename Object, typename Value>
extern __attribute__((sycl_device)) Value
__spirv_AtomicCompareExchange(Object* object, int scope, int semantics, int failure_semantics,
                              Value desired, Value expected) noexcept;

/// @brief Orders the accesses around the call for the work-items of @p scope.
extern __attribute__((sycl_device)) void __spirv_MemoryBarrier(int scope, int semantics) noexcept;

/// @brief Waits for the work-items of @p scope and orders the accesses for those of @p visibility.
extern __attribute__((sycl_device)) void __spirv_ControlBarrier(int scope, int visibility,
                                                                int semantics) noexcept;

/// @brief Returns whether @p value is true for a work-item of the group @p scope.
extern __attribute__((sycl_device)) bool __spirv_GroupNonUniformAny(int scope, bool value) noexcept;

/// @brief Returns the @p word of the work-item @p lane of the group @p scope.
extern __attribute__((sycl_device)) std::uint32_t
__spirv_GroupNonUniformShuffle(int scope, std::uint32_t word, std::uint32_t lane) noexcept;

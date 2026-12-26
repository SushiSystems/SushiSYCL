/**************************************************************************/
/* compile_spirv_instructions.cpp                                         */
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
 * @file compile_spirv_instructions.cpp
 * @brief Checks that the functions named for instructions take each type of the operations.
 * @author Mustafa Garip
 * @see tests/device/target_spirv/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_spirv/spirv_instructions.hpp>

#include <cstdint>
#include <type_traits>

static_assert(
    std::is_same_v<decltype(__spirv_AtomicLoad<std::uint64_t>(static_cast<std::uint64_t*>(nullptr),
                                                              1, 0)),
                   std::uint64_t>);
static_assert(
    std::is_same_v<decltype(__spirv_AtomicFAddEXT(static_cast<double*>(nullptr), 1, 0, 1.0)),
                   double>);

/// @brief Calls each kind of function.
__attribute__((sycl_device)) void use_instructions(std::uint32_t* word, std::int64_t* wide)
{
    __spirv_AtomicStore(word, 1, 0, __spirv_GroupNonUniformShuffle(3, *word, 0U));
    *wide = __spirv_AtomicSMin(wide, 1, 0, std::int64_t{4});
    *word += __spirv_AtomicCompareExchange(word, 1, 0, 0, 1U, 2U);
    *word += __spirv_GroupNonUniformAny(3, *word == 0) ? 1U : 0U;
    __spirv_MemoryBarrier(2, 0x110);
    __spirv_ControlBarrier(2, 2, 0x110);
}

#endif

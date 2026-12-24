/**************************************************************************/
/* compile_spirv_operations.cpp                                           */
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
 * @file compile_spirv_operations.cpp
 * @brief Checks that SPIR-V has the atomic operations of every type and memory.
 * @author Mustafa Garip
 * @see tests/device/target_spirv/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_spirv/spirv_operations.hpp>

#include <SushiSYCL/target_spirv/spirv_target.hpp>

#include "atomic_uses.hpp"

using Target = SushiSYCL::TargetSpirv::SpirvTarget;

/// @brief Uses the operations through the target.
__attribute__((sycl_device)) void use_operations(std::int32_t* word, std::uint64_t* wide,
                                                 float* real, double* precise)
{
    use_atomic_memories<Target>(word, wide, real, precise);
}

#endif

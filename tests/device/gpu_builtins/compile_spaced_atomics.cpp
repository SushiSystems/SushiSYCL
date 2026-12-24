/**************************************************************************/
/* compile_spaced_atomics.cpp                                             */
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
 * @file compile_spaced_atomics.cpp
 * @brief Checks that a device pass compiles the atomic operations of every type and memory.
 * @author Mustafa Garip
 * @see tests/device/gpu_builtins/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/gpu_builtins/spaced_atomics.hpp>

#include <SushiSYCL/gpu_builtins/scoped_operations.hpp>

#include "atomic_uses.hpp"

using Atomics = SushiSYCL::GpuBuiltins::SpacedAtomics<SushiSYCL::GpuBuiltins::ScopedOperations>;

/// @brief Uses the operations with clang's built-ins.
__attribute__((sycl_device)) void use_operations(std::int32_t* word, std::uint64_t* wide,
                                                 float* real, double* precise)
{
    use_atomic_memories<Atomics>(word, wide, real, precise);
}

#endif

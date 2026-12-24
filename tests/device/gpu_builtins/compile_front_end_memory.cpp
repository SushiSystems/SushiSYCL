/**************************************************************************/
/* compile_front_end_memory.cpp                                           */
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
 * @file compile_front_end_memory.cpp
 * @brief Checks that a device pass gives a kernel both kinds of local memory.
 * @author Mustafa Garip
 * @see tests/device/gpu_builtins/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/gpu_builtins/front_end_memory.hpp>

using Memory = SushiSYCL::GpuBuiltins::FrontEndMemory;

/// @brief Writes to memory of each kind.
__attribute__((sycl_device)) void use_local_memory(double value)
{
    *static_cast<double*>(Memory::static_local<sizeof(double), alignof(double)>()) = value;
    *static_cast<double*>(Memory::dynamic_local_base()) = value;
}

#endif

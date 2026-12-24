/**************************************************************************/
/* compile_trap_refusal.cpp                                               */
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
 * @file compile_trap_refusal.cpp
 * @brief Compiles the end of a kernel that asks for too much.
 * @author Mustafa Garip
 * @see tests/device/gpu_builtins/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/gpu_builtins/trap_refusal.hpp>

/// @brief Returns @p value, or ends the kernel when it is negative.
__attribute__((sycl_device)) int refuse_negative(int value)
{
    if (value >= 0)
    {
        return value;
    }
    SushiSYCL::GpuBuiltins::TrapRefusal::refuse("a negative value");
}

#endif

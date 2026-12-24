/**************************************************************************/
/* compile_spirv_variables.cpp                                            */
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
 * @file compile_spirv_variables.cpp
 * @brief Checks that a device pass for SPIR-V reads each variable of a work-item.
 * @author Mustafa Garip
 * @see tests/device/target_spirv/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_spirv/spirv_variables.hpp>

#include <cstdint>

/// @brief Reads every variable.
__attribute__((sycl_device)) void read_variables(std::uint64_t* sum)
{
    *sum = __spirv_BuiltInGlobalInvocationId(0) + __spirv_BuiltInWorkgroupSize(1) +
           __spirv_BuiltInWorkgroupId(2) + __spirv_BuiltInLocalInvocationId(0) +
           __spirv_BuiltInSubgroupSize() + __spirv_BuiltInSubgroupMaxSize() +
           __spirv_BuiltInNumSubgroups() + __spirv_BuiltInSubgroupId() +
           __spirv_BuiltInSubgroupLocalInvocationId();
}

#endif

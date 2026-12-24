/**************************************************************************/
/* compile_architecture_conditions.cpp                                    */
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
 * @file compile_architecture_conditions.cpp
 * @brief Checks the conditions in the pass that compiles this file: the host's or a device's.
 * @author Mustafa Garip
 * @see tests/extension/architectures/README.md
 */

#include <SushiSYCL/architectures/architecture_conditions.hpp>

using namespace SushiSYCL::Extension;
using sycl::ext::oneapi::experimental::arch_category;
using sycl::ext::oneapi::experimental::architecture;

#if defined(__NVPTX__)
static_assert(is_one_of_v<architecture::amd_gpu_gfx1036, architecture::nvidia_gpu_sm_86>);
static_assert(is_in_one_of_v<arch_category::nvidia_gpu>);
static_assert(is_above_v<architecture::nvidia_gpu_sm_80>);
static_assert(is_below_v<architecture::nvidia_gpu_sm_89>);
static_assert(!is_below_v<architecture::amd_gpu_gfx1036>);
static_assert(IsBetween<architecture::nvidia_gpu_sm_80, architecture::nvidia_gpu_sm_86>::value);
static_assert(!IsBetween<architecture::nvidia_gpu_sm_87, architecture::nvidia_gpu_sm_90>::value);
#elif defined(__AMDGCN__)
static_assert(is_one_of_v<architecture::amd_gpu_gfx1036, architecture::nvidia_gpu_sm_86>);
static_assert(is_in_one_of_v<arch_category::intel_gpu, arch_category::amd_gpu>);
static_assert(is_above_v<architecture::amd_gpu_gfx90a>);
static_assert(!is_above_v<architecture::nvidia_gpu_sm_80>);
#elif defined(__SPIR__) || defined(__SPIRV__)
static_assert(!is_in_one_of_v<arch_category::intel_gpu>);
static_assert(!is_above_v<architecture::intel_gpu_bdw>);
#else
static_assert(!is_in_one_of_v<arch_category::nvidia_gpu, arch_category::amd_gpu>);
#endif

static_assert(are_related(architecture::nvidia_gpu_sm_50, architecture::nvidia_gpu_sm_90));
static_assert(!are_related(architecture::nvidia_gpu_sm_50, architecture::intel_gpu_pvc));

/**************************************************************************/
/* compile_architecture.cpp                                               */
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
 * @file compile_architecture.cpp
 * @brief Checks the order of the architectures and their other names.
 * @author Mustafa Garip
 * @see tests/extension/architectures/README.md
 */

#include <SushiSYCL/architectures/architecture.hpp>

using sycl::ext::oneapi::experimental::architecture;

static_assert(architecture::nvidia_gpu_sm_86 < architecture::nvidia_gpu_sm_89);
static_assert(architecture::nvidia_gpu_sm_90 < architecture::nvidia_gpu_sm_90a);
static_assert(architecture::amd_gpu_gfx90a < architecture::amd_gpu_gfx940);
static_assert(architecture::amd_gpu_gfx942 < architecture::amd_gpu_gfx1010);
static_assert(architecture::intel_gpu_acm_g10 < architecture::intel_gpu_pvc);
static_assert(architecture::intel_gpu_12_55_8 == architecture::intel_gpu_dg2_g10);
static_assert(architecture::intel_gpu_12_60_7 == architecture::intel_gpu_pvc);
static_assert(architecture::unknown < architecture::nvidia_gpu_sm_50);

/**************************************************************************/
/* compile_unused_sizes.cpp                                               */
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
 * @file compile_unused_sizes.cpp
 * @brief Compiles the sizes a kernel fixes for a device pass.
 * @author Mustafa Garip
 * @see tests/device/gpu_builtins/README.md
 */

#include <SushiSYCL/gpu_builtins/unused_sizes.hpp>

#include <SushiSYCL/target_contract/takes_fixed_sizes.hpp>

using Target = SushiSYCL::GpuBuiltins::UnusedSizes;

static_assert(SushiSYCL::takes_fixed_sizes_v<Target>);

/// @brief Fixes groups of 1 by 4 by 32 work-items and sub-groups of 32.
__attribute__((sycl_device)) void use_sizes()
{
    Target::fix_group_size<1, 4, 32>();
    Target::fix_sub_group_size<32>();
}

/**************************************************************************/
/* compile_amdgcn_math.cpp                                                */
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
 * @file compile_amdgcn_math.cpp
 * @brief Checks that a device pass for an AMD GPU compiles every math function.
 * @author Mustafa Garip
 * @see tests/device/target_amdgcn/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_amdgcn/amdgcn_math.hpp>

#include <SushiSYCL/target_amdgcn/amdgcn_target.hpp>

#include "target_uses.hpp"

using Target = SushiSYCL::TargetAmdgcn::AmdgcnTarget;

/// @brief Uses the functions of both number types.
__attribute__((sycl_device)) void use_numbers(float* narrow, double* wide)
{
    narrow[0] = use_math<Target>(narrow[1], narrow[2], 3);
    wide[0] = use_math<Target>(wide[1], wide[2], 3);
}

#endif

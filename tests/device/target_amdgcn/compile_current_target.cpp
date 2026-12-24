/**************************************************************************/
/* compile_current_target.cpp                                             */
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
 * @file compile_current_target.cpp
 * @brief Checks that the header makes an AMD GPU the target of the pass.
 * @author Mustafa Garip
 * @see tests/device/target_amdgcn/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_amdgcn/current_target.hpp>

#include <type_traits>

static_assert(std::is_same_v<SushiSYCL::CurrentTarget, SushiSYCL::TargetAmdgcn::AmdgcnTarget>);

#endif

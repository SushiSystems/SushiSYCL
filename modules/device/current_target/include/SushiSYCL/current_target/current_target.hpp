/**************************************************************************/
/* current_target.hpp                                                     */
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
 * @file current_target.hpp
 * @brief Names the device target the running compiler pass compiles kernels for.
 * @author Mustafa Garip
 * @see modules/device/current_target/README.md
 */

#pragma once

#include <SushiSYCL/target_contract/is_target_intrinsics.hpp>

#if defined(__SUSHISYCL_TARGET_HEADER__)
#include __SUSHISYCL_TARGET_HEADER__
#else
#include <SushiSYCL/target_host/current_target.hpp>
#endif

namespace SushiSYCL
{
    static_assert(is_target_intrinsics_v<CurrentTarget>,
                  "The target of this pass lacks something SushiSYCL's kernels need.");
} // namespace SushiSYCL

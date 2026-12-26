/**************************************************************************/
/* compile_nvptx_kernel_object.cpp                                        */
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
 * @file compile_nvptx_kernel_object.cpp
 * @brief Checks at compile time that the target takes the kernel objects a device tells of.
 * @author Mustafa Garip
 * @see tests/device/target_nvptx/README.md
 */

#include <SushiSYCL/target_nvptx/nvptx_kernel_object.hpp>

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_nvptx/nvptx_target.hpp>

static_assert(SushiSYCL::TargetNvptx::K_NVPTX_KERNEL_OBJECT_BYTES == 4352);
static_assert(SushiSYCL::TargetNvptx::NvptxTarget::K_MAX_KERNEL_PARAM_BYTES ==
              SushiSYCL::TargetNvptx::K_NVPTX_KERNEL_OBJECT_BYTES);

#endif

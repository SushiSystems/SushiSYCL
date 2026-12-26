/**************************************************************************/
/* intel_descriptors.hpp                                                  */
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
 * @file intel_descriptors.hpp
 * @brief Includes every descriptor of `sycl_ext_intel_device_info` and defines its macro.
 * @author Mustafa Garip
 * @see modules/extension/intel_descriptors/README.md
 */

#pragma once

#include <SushiSYCL/intel_descriptors/identity_descriptors.hpp>
#include <SushiSYCL/intel_descriptors/memory_descriptors.hpp>
#include <SushiSYCL/intel_descriptors/unit_descriptors.hpp>

/// @brief Is the version of `sycl_ext_intel_device_info` SushiSYCL has.
#define SYCL_EXT_INTEL_DEVICE_INFO 6

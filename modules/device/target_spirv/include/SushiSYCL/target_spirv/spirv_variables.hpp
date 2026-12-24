/**************************************************************************/
/* spirv_variables.hpp                                                    */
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
 * @file spirv_variables.hpp
 * @brief Declares SPIR-V's variables of a work-item; dimension 0 is the fastest.
 * @author Mustafa Garip
 * @see modules/device/target_spirv/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

/// @brief Returns the number of the work-item in the launch, along @p dimension.
extern __attribute__((sycl_device, const)) std::size_t
__spirv_BuiltInGlobalInvocationId(int dimension);

/// @brief Returns how many work-items a work-group has along @p dimension.
extern __attribute__((sycl_device, const)) std::size_t __spirv_BuiltInWorkgroupSize(int dimension);

/// @brief Returns the number of the work-group in the launch, along @p dimension.
extern __attribute__((sycl_device, const)) std::size_t __spirv_BuiltInWorkgroupId(int dimension);

/// @brief Returns the number of the work-item in its work-group, along @p dimension.
extern __attribute__((sycl_device, const)) std::size_t
__spirv_BuiltInLocalInvocationId(int dimension);

/// @brief Returns how many work-items the sub-group holds.
extern __attribute__((sycl_device, const)) std::uint32_t __spirv_BuiltInSubgroupSize();

/// @brief Returns how many work-items a full sub-group holds.
extern __attribute__((sycl_device, const)) std::uint32_t __spirv_BuiltInSubgroupMaxSize();

/// @brief Returns how many sub-groups the work-group has.
extern __attribute__((sycl_device, const)) std::uint32_t __spirv_BuiltInNumSubgroups();

/// @brief Returns the number of the sub-group in its work-group.
extern __attribute__((sycl_device, const)) std::uint32_t __spirv_BuiltInSubgroupId();

/// @brief Returns the number of the work-item in its sub-group.
extern __attribute__((sycl_device, const)) std::uint32_t __spirv_BuiltInSubgroupLocalInvocationId();

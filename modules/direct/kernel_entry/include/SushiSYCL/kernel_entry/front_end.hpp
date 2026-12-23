/**************************************************************************/
/* front_end.hpp                                                          */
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
 * @file front_end.hpp
 * @brief Tells whether the compiler of this source turns kernels into launches.
 * @author Mustafa Garip
 * @see modules/direct/kernel_entry/README.md
 */

#pragma once

/// @brief Is 1 in a source compiled for SYCL, whose compiler then defines the macro below, else 0.
#if defined(SYCL_LANGUAGE_VERSION)
#define SUSHISYCL_COMPILES_KERNELS 1
#else
#define SUSHISYCL_COMPILES_KERNELS 0
#endif

#if SUSHISYCL_COMPILES_KERNELS
#if !defined(__clang__) || __clang_major__ < 23
#error "SushiSYCL's kernels need clang 23 or later as the front end of sushisycl++."
#endif
#if defined(__SYCL_DEVICE_ONLY__)
#error "SushiSYCL compiles kernels for the host target alone so far (-fsycl-targets=host)."
#endif
/// @brief Marks the function whose body is the kernel named @p Name.
#define SUSHISYCL_KERNEL_ENTRY_POINT(Name) [[clang::sycl_kernel_entry_point(Name)]]
#endif

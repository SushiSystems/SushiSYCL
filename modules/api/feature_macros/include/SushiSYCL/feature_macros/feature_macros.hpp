/**************************************************************************/
/* feature_macros.hpp                                                     */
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
 * @file feature_macros.hpp
 * @brief Defines the macros that name the SYCL version and this implementation.
 * @author Mustafa Garip
 * @see modules/api/feature_macros/README.md
 */

#pragma once

// The header below asks whether the compiler itself defined the next macro, so it comes first.
#include <SushiSYCL/kernel_entry/front_end.hpp>

#if !defined(SYCL_LANGUAGE_VERSION)
/// @brief Holds the version of the specification: SYCL 2020.
#define SYCL_LANGUAGE_VERSION 202012L
#endif

/// @brief Is defined by SushiSYCL alone.
#define SYCL_IMPLEMENTATION_SUSHISYCL 1

/// @brief Holds the major number of the library version.
#define SUSHISYCL_VERSION_MAJOR 0

/// @brief Holds the minor number of the library version.
#define SUSHISYCL_VERSION_MINOR 0

/// @brief Holds the patch number of the library version.
#define SUSHISYCL_VERSION_PATCH 0

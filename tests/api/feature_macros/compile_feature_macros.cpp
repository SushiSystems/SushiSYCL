/**************************************************************************/
/* compile_feature_macros.cpp                                             */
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
 * @file compile_feature_macros.cpp
 * @brief Checks at compile time the macros a program asks for the implementation.
 * @author Mustafa Garip
 * @see tests/api/feature_macros/README.md
 */

#include <SushiSYCL/feature_macros/feature_macros.hpp>

#include <SushiSYCL/version/version.hpp>

static_assert(SYCL_LANGUAGE_VERSION == 202012L);
static_assert(SYCL_IMPLEMENTATION_SUSHISYCL == 1);
static_assert(SUSHISYCL_VERSION_MAJOR == SushiSYCL::K_VERSION_MAJOR);
static_assert(SUSHISYCL_VERSION_MINOR == SushiSYCL::K_VERSION_MINOR);
static_assert(SUSHISYCL_VERSION_PATCH == SushiSYCL::K_VERSION_PATCH);
static_assert(SUSHISYCL_COMPILES_KERNELS == 0);

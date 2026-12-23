/**************************************************************************/
/* language_mode.hpp                                                      */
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
 * @file language_mode.hpp
 * @brief Declares the macro that names a test after the language mode its source is compiled in.
 * @author Mustafa Garip
 * @see tests/README.md
 */

#pragma once

#include <SushiSYCL/kernel_entry/front_end.hpp>

#if !SUSHISYCL_COMPILES_KERNELS || !defined(SY_LANGUAGE_NAME)
#error "This source holds kernels; list it in KERNEL_SOURCES of its test program."
#endif

/// @brief Names the test @p name of this language mode, as in `RunsOnceInCxx17`.
#define SY_IN_MODE(name) SY_JOIN_MODE(name, SY_LANGUAGE_NAME)

/// @brief Expands @p mode before the tokens are joined.
#define SY_JOIN_MODE(name, mode) SY_JOIN_TOKENS(name, mode)

/// @brief Joins two tokens.
#define SY_JOIN_TOKENS(name, mode) name##mode

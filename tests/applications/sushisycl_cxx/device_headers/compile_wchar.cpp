/**************************************************************************/
/* compile_wchar.cpp                                                      */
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
 * @file compile_wchar.cpp
 * @brief Checks that a device pass leaves the vector intrinsics of Windows out until a source asks.
 * @author Mustafa Garip
 * @see tests/applications/sushisycl_cxx/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__) && defined(__x86_64__)
#include <string>

#include <sycl/sycl.hpp>

#if defined(__AVX512FINTRIN_H)
#error "a device pass read vector intrinsics no source asked for"
#endif

#include <immintrin.h>

static_assert(sizeof(_mm512_setzero_ps()) == 64, "a source that names the header gets all of it");
#endif

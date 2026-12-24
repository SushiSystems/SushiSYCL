/**************************************************************************/
/* compile_native_half.cpp                                                */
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
 * @file compile_native_half.cpp
 * @brief Checks the numbers `_Float16` turns into and back, at the ends of the format and at a tie.
 * @author Mustafa Garip
 * @see tests/device/gpu_builtins/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/gpu_builtins/native_half.hpp>

using Half = SushiSYCL::GpuBuiltins::NativeHalf;

static_assert(Half::widen_half(0x3C00) == 1.0F && Half::widen_half(0x7BFF) == 65504.0F);
static_assert(Half::widen_half(0x0001) == 0x1p-24F);
static_assert(Half::narrow_to_half(1.0F) == 0x3C00 && Half::narrow_to_half(65520.0F) == 0x7C00);
static_assert(Half::narrow_to_half(0x1.002p0F) == 0x3C00, "A tie goes to the even number.");
static_assert(Half::narrow_to_half(0x1.0020000000001p0) == 0x3C01, "A double is rounded once.");

#endif

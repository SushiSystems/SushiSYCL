/**************************************************************************/
/* compile_memory_comparison.cpp                                          */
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
 * @file compile_memory_comparison.cpp
 * @brief Checks that a kernel compares bytes with the library's own `memcmp`.
 * @author Mustafa Garip
 * @see tests/device/gpu_builtins/README.md
 */

#include <SushiSYCL/gpu_builtins/memory_comparison.hpp>

#include <cstring>

/// @brief Compares numbers through both names of the function.
__attribute__((sycl_device)) bool use_comparison(const int* left, const int* right,
                                                 std::size_t count)
{
    return std::memcmp(left, right, count * sizeof(int)) == 0 && memcmp(left, right, 4) == 0;
}

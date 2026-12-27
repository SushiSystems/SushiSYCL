/**************************************************************************/
/* memory_comparison.hpp                                                  */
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
 * @file memory_comparison.hpp
 * @brief Defines the `memcmp` a GPU's kernels call through the standard library.
 * @author Mustafa Garip
 * @see modules/device/gpu_builtins/README.md
 */

#pragma once

#if defined(__SYCL_DEVICE_ONLY__)
#include <cstddef>

// The C library of Linux declares it noexcept and that of Windows does not; clang wants the same.
#if defined(_WIN32)
#define SY_MEMCMP_NOEXCEPT
#else
#define SY_MEMCMP_NOEXCEPT noexcept
#endif

/// @brief Compares @p count bytes and returns the sign of the first difference, 0 without one.
extern "C" inline int memcmp(const void* left, const void* right,
                             std::size_t count) SY_MEMCMP_NOEXCEPT
{
    const auto* const first = static_cast<const unsigned char*>(left);
    const auto* const second = static_cast<const unsigned char*>(right);
    for (std::size_t index = 0; index < count; ++index)
    {
        if (first[index] != second[index])
        {
            return first[index] < second[index] ? -1 : 1;
        }
    }
    return 0;
}

#undef SY_MEMCMP_NOEXCEPT
#endif

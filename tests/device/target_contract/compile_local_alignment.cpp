/**************************************************************************/
/* compile_local_alignment.cpp                                            */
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
 * @file compile_local_alignment.cpp
 * @brief Checks that dynamic local memory is aligned for every SYCL type.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/local_alignment.hpp>

#include <cstddef>

using SushiSYCL::K_DYNAMIC_LOCAL_ALIGNMENT;

namespace
{
    /// @brief Counts the bytes of `sycl::vec<double, 16>`, the SYCL type with the largest alignment.
    constexpr std::size_t K_LARGEST_VECTOR = 16 * sizeof(double);
} // namespace

static_assert(K_DYNAMIC_LOCAL_ALIGNMENT >= K_LARGEST_VECTOR);
static_assert((K_DYNAMIC_LOCAL_ALIGNMENT & (K_DYNAMIC_LOCAL_ALIGNMENT - 1)) == 0);

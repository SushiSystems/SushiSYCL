/**************************************************************************/
/* compile_kernel_needs.cpp                                               */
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
 * @file compile_kernel_needs.cpp
 * @brief Checks what a kernel asks for with and without a specialisation.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/kernel_needs.hpp>

namespace KernelNeedsChecks
{
    /// @brief Asks for sub-groups of 16.
    struct Picky
    {
    };
} // namespace KernelNeedsChecks

template <>
struct SushiSYCL::KernelNeeds<KernelNeedsChecks::Picky>
{
        static constexpr GroupNeeds K_GROUPS{};
        static constexpr DeviceNeeds K_DEVICE{16, nullptr, 0};
};

static_assert(SushiSYCL::KernelNeeds<int>::K_DEVICE.is_empty());
static_assert(!SushiSYCL::KernelNeeds<int>::K_GROUPS.fixes_size());
static_assert(SushiSYCL::KernelNeeds<KernelNeedsChecks::Picky>::K_DEVICE.sub_group_size == 16);

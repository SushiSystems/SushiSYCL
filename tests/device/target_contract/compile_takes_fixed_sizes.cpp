/**************************************************************************/
/* compile_takes_fixed_sizes.cpp                                          */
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
 * @file compile_takes_fixed_sizes.cpp
 * @brief Checks which targets take the sizes a kernel fixes.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/takes_fixed_sizes.hpp>

#include <cstdint>

namespace FixedSizeChecks
{
    /// @brief Takes the size of a work-group alone.
    struct WithoutSubGroups
    {
            template <std::uint32_t Slices, std::uint32_t Rows, std::uint32_t Columns>
            static void fix_group_size();
    };

    /// @brief Takes both.
    struct Complete : WithoutSubGroups
    {
            template <std::uint32_t Size>
            static void fix_sub_group_size();
    };
} // namespace FixedSizeChecks

static_assert(SushiSYCL::takes_fixed_sizes_v<FixedSizeChecks::Complete>);
static_assert(!SushiSYCL::takes_fixed_sizes_v<FixedSizeChecks::WithoutSubGroups>);
static_assert(!SushiSYCL::takes_fixed_sizes_v<int>);

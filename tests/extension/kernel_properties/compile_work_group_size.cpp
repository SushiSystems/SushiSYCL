/**************************************************************************/
/* compile_work_group_size.cpp                                            */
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
 * @file compile_work_group_size.cpp
 * @brief Checks what the properties of work-groups hold and ask for.
 * @author Mustafa Garip
 * @see tests/extension/kernel_properties/README.md
 */

#include <SushiSYCL/kernel_properties/work_group_size.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

namespace WorkGroupSizeChecks
{
    /// @brief Returns what @p Property asks of a work-group.
    template <typename Property>
    constexpr SushiSYCL::GroupNeeds asked_by(Property)
    {
        SushiSYCL::GroupNeeds groups;
        SushiSYCL::DeviceNeeds device;
        Property::ask(groups, device);
        return groups;
    }
} // namespace WorkGroupSizeChecks

using WorkGroupSizeChecks::asked_by;

static_assert(experimental::work_group_size<8>[0] == 8);
static_assert(experimental::work_group_size<2, 4, 8>[1] == 4);
static_assert(experimental::work_group_size_hint<2, 4>[1] == 4);
static_assert(experimental::max_work_group_size<16>[0] == 16);
static_assert(experimental::max_linear_work_group_size<64>.value == 64);
static_assert(asked_by(experimental::work_group_size<4, 8>).dimensions == 2);
static_assert(asked_by(experimental::work_group_size<4, 8>).takes({{1, 4, 8}}));
static_assert(!asked_by(experimental::work_group_size<4, 8>).takes({{1, 8, 4}}));
static_assert(asked_by(experimental::work_group_size_hint<4, 8>).takes({{1, 8, 4}}));
static_assert(!asked_by(experimental::max_work_group_size<4, 8>).takes({{1, 8, 4}}));
static_assert(!asked_by(experimental::max_linear_work_group_size<64>).takes({{1, 9, 8}}));

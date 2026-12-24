/**************************************************************************/
/* compile_sub_group_size.cpp                                             */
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
 * @file compile_sub_group_size.cpp
 * @brief Checks what the property of sub-groups holds and asks for.
 * @author Mustafa Garip
 * @see tests/extension/kernel_properties/README.md
 */

#include <SushiSYCL/kernel_properties/sub_group_size.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

namespace SubGroupSizeChecks
{
    /// @brief Returns the size @p Property asks of a device.
    template <typename Property>
    constexpr std::uint32_t asked_by(Property)
    {
        SushiSYCL::GroupNeeds groups;
        SushiSYCL::DeviceNeeds device;
        Property::ask(groups, device);
        return device.sub_group_size;
    }
} // namespace SubGroupSizeChecks

static_assert(experimental::sub_group_size<16>.value == 16);
static_assert(SubGroupSizeChecks::asked_by(experimental::sub_group_size<16>) == 16);

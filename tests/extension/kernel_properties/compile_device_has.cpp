/**************************************************************************/
/* compile_device_has.cpp                                                 */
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
 * @file compile_device_has.cpp
 * @brief Checks the aspects of the property `device_has` and the questions they become.
 * @author Mustafa Garip
 * @see tests/extension/kernel_properties/README.md
 */

#include <SushiSYCL/kernel_properties/device_has.hpp>

using sycl::aspect;
namespace experimental = sycl::ext::oneapi::experimental;

namespace DeviceHasChecks
{
    /// @brief Returns what @p Property asks of a device.
    template <typename Property>
    constexpr SushiSYCL::DeviceNeeds asked_by(Property)
    {
        SushiSYCL::GroupNeeds groups;
        SushiSYCL::DeviceNeeds device;
        Property::ask(groups, device);
        return device;
    }

    inline constexpr SushiSYCL::DeviceNeeds K_BOTH =
        asked_by(experimental::device_has<aspect::fp64, aspect::atomic64>);
} // namespace DeviceHasChecks

static_assert(experimental::device_has<aspect::fp64, aspect::atomic64>.value[1] ==
              aspect::atomic64);
static_assert(experimental::device_has<>.value.empty());
static_assert(DeviceHasChecks::K_BOTH.flag_count == 2);
static_assert(DeviceHasChecks::K_BOTH.flags[0][8] == 'f' &&
              DeviceHasChecks::K_BOTH.flags[1][8] == 'a');
static_assert(DeviceHasChecks::asked_by(experimental::device_has<aspect::gpu>).flag_count == 1);
static_assert(DeviceHasChecks::asked_by(experimental::device_has<>).is_empty());

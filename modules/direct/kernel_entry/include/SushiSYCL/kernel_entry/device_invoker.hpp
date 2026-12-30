/**************************************************************************/
/* device_invoker.hpp                                                     */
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
 * @file device_invoker.hpp
 * @brief Declares how the device runs one work-item of a launch.
 * @author Mustafa Garip
 * @see modules/direct/kernel_entry/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/group_needs.hpp>
#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/kernel_entry/group_item.hpp>
#include <SushiSYCL/kernel_entry/range_item.hpp>
#include <SushiSYCL/target_contract/has_launch_place.hpp>
#include <SushiSYCL/target_contract/takes_fixed_sizes.hpp>

namespace SushiSYCL
{
    /// @brief Tells the target the sizes the kernel of @p Argument fixes.
    template <typename Argument>
    [[gnu::always_inline]] inline void fix_launch_sizes()
    {
        static_assert(takes_fixed_sizes_v<CurrentTarget>,
                      "The target of this device pass takes no group sizes from a kernel.");
        constexpr GroupNeeds groups = Argument::Needs::K_GROUPS;
        constexpr DeviceNeeds device = Argument::Needs::K_DEVICE;
        if constexpr (Argument::K_HAS_WORK_GROUPS && groups.fixes_size())
        {
            CurrentTarget::template fix_group_size<
                static_cast<std::uint32_t>(groups.size.counts[0]),
                static_cast<std::uint32_t>(groups.size.counts[1]),
                static_cast<std::uint32_t>(groups.size.counts[2])>();
        }
        if constexpr (device.sub_group_size != 0)
        {
            CurrentTarget::template fix_sub_group_size<device.sub_group_size>();
        }
    }

    /// @brief Runs the calling work-item of the device's launch.
    /// @tparam End Says whether a launch of a plain range may have work-items past its end.
    template <RangeEnd End, typename Argument>
    [[gnu::always_inline]] inline void run_on_device(const Argument& argument)
    {
        static_assert(has_launch_place_v<CurrentTarget>,
                      "The target of this device pass does not say which work-item runs.");
        static_assert(sizeof(Argument) <= CurrentTarget::K_MAX_KERNEL_PARAM_BYTES,
                      "The kernel captures more bytes than this device takes as an argument.");
        fix_launch_sizes<Argument>();
        if constexpr (Argument::K_HAS_WORK_GROUPS)
        {
            run_group_item(argument, CurrentTarget::place());
        }
        else
        {
            constexpr RangeEnd K_END = Argument::K_ALWAYS_FILLS_GROUPS ? RangeEnd::Met : End;
            run_range_item<K_END>(argument, CurrentTarget::range_item());
        }
    }
} // namespace SushiSYCL

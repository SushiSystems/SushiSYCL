/**************************************************************************/
/* has_launch_place.hpp                                                   */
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
 * @file has_launch_place.hpp
 * @brief Asks whether a target tells a kernel's entry point which work-item it is.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace SushiSYCL
{
    /// @brief Is true for a target whose device starts the kernel, not a backend of the library.
    template <typename Target, typename = void>
    inline constexpr bool has_launch_place_v = false;

    /// @brief Asks for the place, the number in a plain range and the largest kernel object.
    template <typename Target>
    inline constexpr bool has_launch_place_v<
        Target, std::void_t<decltype(Target::place()), decltype(Target::range_item()),
                            decltype(Target::K_MAX_KERNEL_PARAM_BYTES)>> =
        std::is_same_v<decltype(Target::place()), WorkItemPlace> &&
        std::is_same_v<decltype(Target::range_item()), std::uint64_t> &&
        std::is_same_v<decltype(Target::K_MAX_KERNEL_PARAM_BYTES), const std::size_t>;
} // namespace SushiSYCL

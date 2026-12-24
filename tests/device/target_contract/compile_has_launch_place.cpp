/**************************************************************************/
/* compile_has_launch_place.cpp                                           */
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
 * @file compile_has_launch_place.cpp
 * @brief Checks which targets can start a kernel.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/has_launch_place.hpp>

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace LaunchPlaceChecks
{
    /// @brief Knows the work-item alone.
    struct WithoutLimit
    {
            static SushiSYCL::WorkItemPlace place();
            static std::uint64_t range_item();
    };

    /// @brief Offers all three.
    struct Complete : WithoutLimit
    {
            static constexpr std::size_t K_MAX_KERNEL_PARAM_BYTES = 1024;
    };
} // namespace LaunchPlaceChecks

static_assert(SushiSYCL::has_launch_place_v<LaunchPlaceChecks::Complete>);
static_assert(!SushiSYCL::has_launch_place_v<LaunchPlaceChecks::WithoutLimit>);
static_assert(!SushiSYCL::has_launch_place_v<int>);

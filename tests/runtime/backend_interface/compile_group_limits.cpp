/**************************************************************************/
/* compile_group_limits.cpp                                               */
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
 * @file compile_group_limits.cpp
 * @brief Checks which work-groups fit a launch and a device.
 * @author Mustafa Garip
 * @see tests/runtime/backend_interface/README.md
 */

#include <SushiSYCL/backend_interface/group_limits.hpp>

#include <array>
#include <cstdint>

using namespace SushiSYCL::Runtime;

namespace GroupLimitChecks
{
    /// @brief Returns whether groups of @p local fit a range of 4 x 6 x 64 on a device whose groups
    /// hold 128 work-items and 4 slices at most.
    constexpr bool fits(std::array<std::uint64_t, 3> local)
    {
        KernelLaunch launch;
        launch.global_range = {4, 6, 64};
        launch.local_range = local;
        return has_fitting_groups(launch, {128, {2, 128, 128}});
    }
} // namespace GroupLimitChecks

using GroupLimitChecks::fits;

static_assert(fits({0, 0, 0}));
static_assert(fits({1, 1, 1}));
static_assert(fits({2, 2, 32}));
static_assert(!fits({2, 2, 64}));
static_assert(!fits({4, 1, 1}));
static_assert(!fits({1, 4, 1}));
static_assert(!fits({1, 0, 1}));
static_assert(!fits({2, ~std::uint64_t{0}, 2}));

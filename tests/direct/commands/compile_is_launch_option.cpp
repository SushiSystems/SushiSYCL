/**************************************************************************/
/* compile_is_launch_option.cpp                                           */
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
 * @file compile_is_launch_option.cpp
 * @brief Checks which types may follow the kernel of a launch.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/is_launch_option.hpp>

#include <SushiSYCL/commands/launch_request.hpp>

namespace LaunchOptionChecks
{
    /// @brief Changes a launch.
    struct Changes
    {
            void apply_to(SushiSYCL::LaunchRequest& request) const;
    };

    /// @brief Changes itself, so a constant one cannot be used.
    struct ChangesItself
    {
            void apply_to(SushiSYCL::LaunchRequest& request);
    };
} // namespace LaunchOptionChecks

static_assert(SushiSYCL::is_launch_option_v<LaunchOptionChecks::Changes>);
static_assert(!SushiSYCL::is_launch_option_v<LaunchOptionChecks::ChangesItself>);
static_assert(!SushiSYCL::is_launch_option_v<int>);

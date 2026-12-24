/**************************************************************************/
/* compile_cooperative.cpp                                                */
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
 * @file compile_cooperative.cpp
 * @brief Checks at compile time what the option for groups that wait for each other asks for.
 * @author Mustafa Garip
 * @see tests/direct/launch_options/README.md
 */

#include <SushiSYCL/launch_options/cooperative.hpp>

#include <SushiSYCL/commands/is_launch_option.hpp>

namespace CooperativeChecks
{
    /// @brief Returns whether a launch with the option runs its groups at once.
    constexpr bool runs_together()
    {
        SushiSYCL::LaunchRequest request;
        SushiSYCL::Cooperative{}.apply_to(request);
        return request.runs_together;
    }
} // namespace CooperativeChecks

static_assert(SushiSYCL::is_launch_option_v<SushiSYCL::Cooperative>);
static_assert(CooperativeChecks::runs_together());

/**************************************************************************/
/* cooperative.hpp                                                        */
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
 * @file cooperative.hpp
 * @brief Declares the option that runs all work-groups of a launch at once.
 * @author Mustafa Garip
 * @see modules/direct/launch_options/README.md
 */

#pragma once

#include <SushiSYCL/commands/launch_request.hpp>

namespace SushiSYCL
{
    /// @brief Runs all work-groups of a launch at once, so that they may wait for each other.
    struct Cooperative
    {
            /// @brief Asks @p request for it.
            constexpr void apply_to(LaunchRequest& request) const noexcept
            {
                request.runs_together = true;
            }
    };
} // namespace SushiSYCL

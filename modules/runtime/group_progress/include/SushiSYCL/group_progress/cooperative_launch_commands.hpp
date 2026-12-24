/**************************************************************************/
/* cooperative_launch_commands.hpp                                        */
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
 * @file cooperative_launch_commands.hpp
 * @brief Declares the command that launches work-groups together.
 * @author Mustafa Garip
 * @see modules/runtime/group_progress/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/group_progress/cooperative_launch.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/held_launch.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Launches a copy of a kernel object with all its groups at once.
    struct HeldCooperativeLaunch
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            CooperativeLaunchCapability& capability; /**< Launches the groups together. */
            HeldLaunch held_launch;                  /**< Owns the launch. */

            /// @brief Gives the launch to @p stream.
            Status run(Stream& stream) const
            {
                return capability.launch(stream, held_launch.launch());
            }
    };

    /// @brief Launches a kernel with all its groups at once; the launch and its kernel object stay
    /// with the caller.
    struct CooperativeLaunchCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            CooperativeLaunchCapability& capability; /**< Launches the groups together. */
            const KernelLaunch& launch;              /**< Holds the launch. */

            /// @brief Gives the launch to @p stream.
            Status run(Stream& stream) const
            {
                return capability.launch(stream, launch);
            }

            /// @brief Returns the launch with a copy of its kernel object.
            [[nodiscard]] HeldCooperativeLaunch held() const
            {
                return {capability, HeldLaunch(launch)};
            }
    };
} // namespace SushiSYCL::Runtime

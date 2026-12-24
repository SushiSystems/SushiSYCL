/**************************************************************************/
/* cooperative_launch.hpp                                                 */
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
 * @file cooperative_launch.hpp
 * @brief Declares launches whose work-groups wait for each other.
 * @author Mustafa Garip
 * @see modules/runtime/group_progress/README.md
 */

#pragma once

#include <cstdint>
#include <string_view>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Runs all work-groups of a launch at once, so that they may wait for each other; any
    /// thread may call it.
    class CooperativeLaunchCapability
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "cooperative_launch";

            virtual ~CooperativeLaunchCapability() = default;

            /// @brief Returns how many work-groups of the size and the local memory of @p launch the
            /// device runs at once; how many @p launch has is not looked at.
            /// @pre @p launch has work-groups.
            [[nodiscard]] virtual Result<std::uint64_t> most_groups(const KernelLaunch& launch) = 0;

            /// @brief Gives @p launch to @p stream as `Stream::launch` does, with every group at once.
            /// @pre @p launch has work-groups, and no more than `most_groups` returns.
            virtual Status launch(Stream& stream, const KernelLaunch& launch) = 0;
    };
} // namespace SushiSYCL::Runtime

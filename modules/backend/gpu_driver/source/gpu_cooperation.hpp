/**************************************************************************/
/* gpu_cooperation.hpp                                                    */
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
 * @file gpu_cooperation.hpp
 * @brief Declares the launches of a GPU whose work-groups wait for each other.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/gpu_driver/command_calls.hpp>
#include <SushiSYCL/gpu_driver/cooperative_calls.hpp>
#include <SushiSYCL/group_progress/cooperative_launch.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Launches through the driver's calls for groups that run at once.
    class GpuCooperation final : public Runtime::CooperativeLaunchCapability
    {
        public:
            /// @brief Launches through @p calls for the device of @p commands; both outlive the
            /// object.
            GpuCooperation(CooperativeCalls& calls, const CommandCalls& commands) noexcept;

            [[nodiscard]] Result<std::uint64_t>
            most_groups(const Runtime::KernelLaunch& launch) override;
            Status launch(Runtime::Stream& stream, const Runtime::KernelLaunch& launch) override;

        private:
            CooperativeCalls& calls_;
            const CommandCalls& commands_;
    };
} // namespace SushiSYCL::GpuBackend

/**************************************************************************/
/* group_launch.hpp                                                       */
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
 * @file group_launch.hpp
 * @brief Declares how the library turns a program's launch into a command of the runtime.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/group_progress/cooperative_launch.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    class Context;
} // namespace SushiSYCL::Runtime

namespace SushiSYCL::Api
{
    /// @brief Returns @p request as a backend takes it, for the kernel @p kernel.
    [[nodiscard]] Runtime::KernelLaunch kernel_launch_of(const LaunchRequest& request,
                                                         Runtime::KernelHandle kernel) noexcept;

    /**
     * @brief Returns what runs all groups of @p launch at once on the device of @p context.
     *
     * @return `Status::Unsupported` from a device that cannot, and `Status::InvalidGroupSize` for a
     *         launch without work-groups or with more of them than the device runs at once.
     */
    [[nodiscard]] Result<Runtime::CooperativeLaunchCapability*>
    find_cooperation(Runtime::Context& context, const Runtime::KernelLaunch& launch);
} // namespace SushiSYCL::Api

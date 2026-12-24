/**************************************************************************/
/* grid_launch.hpp                                                        */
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
 * @file grid_launch.hpp
 * @brief Declares how a launch of the runtime becomes one of a driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/gpu_driver/stream_calls.hpp>
#include <SushiSYCL/launch_groups/launch_groups.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::GpuBackend
{
    /**
     * @brief Returns @p launch as a driver takes it; one without a work-item has no group.
     *
     * A launch over @p limits, or with a kernel object of another size than the kernel takes, is
     * refused with one `ERROR` line.
     */
    [[nodiscard]] Result<GridLaunch> grid_launch_of(const Runtime::KernelLaunch& launch,
                                                    const Runtime::GridLimits& limits);

    /// @brief Returns one work-group of @p launch, whose kernel object is not looked at.
    /// @pre @p launch has work-groups.
    [[nodiscard]] Result<GridLaunch> one_group_of(const Runtime::KernelLaunch& launch,
                                                  const Runtime::GridLimits& limits);
} // namespace SushiSYCL::GpuBackend

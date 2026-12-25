/**************************************************************************/
/* gpu_cooperation.cpp                                                    */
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
 * @file gpu_cooperation.cpp
 * @brief Launches kernels of a GPU whose work-groups wait for each other.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_cooperation.hpp"

#include "gpu_stream.hpp"
#include "grid_launch.hpp"

namespace SushiSYCL::GpuBackend
{
    GpuCooperation::GpuCooperation(CooperativeCalls& calls, const CommandCalls& commands) noexcept
        : calls_(calls), commands_(commands)
    {
    }

    Result<std::uint64_t> GpuCooperation::most_groups(const Runtime::KernelLaunch& launch)
    {
        const Result<GridLaunch> group = one_group_of(launch, commands_.grid_limits());
        return group ? calls_.resident_groups(group.value()) : group.status();
    }

    Status GpuCooperation::launch(Runtime::Stream& stream, const Runtime::KernelLaunch& launch)
    {
        const Result<StreamHandle> lane = driver_stream_of(stream);
        if (!lane)
        {
            return lane.status();
        }
        const Result<GridLaunch> grid = grid_launch_of(launch, commands_.grid_limits());
        if (!grid || grid.value().is_empty())
        {
            return grid.status();
        }
        return calls_.launch_together(lane.value(), grid.value());
    }
} // namespace SushiSYCL::GpuBackend

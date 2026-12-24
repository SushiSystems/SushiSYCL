/**************************************************************************/
/* grid_launch.cpp                                                        */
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
 * @file grid_launch.cpp
 * @brief Turns a launch of the runtime into one of a driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "grid_launch.hpp"

#include <array>
#include <cstdint>
#include <limits>
#include <optional>

#include <SushiSYCL/logging/log.hpp>

#include "gpu_driver_log_category.hpp"
#include "gpu_kernel_loader.hpp"

namespace SushiSYCL::GpuBackend
{
    namespace
    {
        /// @brief Returns @p values in the width of a driver's call.
        /// @pre Each value fits.
        std::array<std::uint32_t, 3> narrow(const std::array<std::uint64_t, 3>& values) noexcept
        {
            return {static_cast<std::uint32_t>(values[0]), static_cast<std::uint32_t>(values[1]),
                    static_cast<std::uint32_t>(values[2])};
        }

        /// @brief Returns @p launch as a driver takes it, or refuses one over @p limits.
        Result<GridLaunch> sized_launch(const Runtime::KernelLaunch& launch,
                                        const Runtime::GridLimits& limits)
        {
            const Runtime::LaunchGroups groups = Runtime::launch_groups(launch);
            if (groups.is_empty())
            {
                return GridLaunch{};
            }
            const std::optional<Runtime::LaunchGroups> fitting =
                Runtime::fitting_groups(groups, limits);
            if (!fitting || launch.dynamic_local_size > std::numeric_limits<std::uint32_t>::max())
            {
                SY_LOG_ERROR(
                    K_GPU_DRIVER_LOG_CATEGORY,
                    "{}x{}x{} groups of {}x{}x{} work-items with {} bytes of local memory are "
                    "more than one launch of the device takes; the launch is refused",
                    groups.counts[0], groups.counts[1], groups.counts[2], groups.sizes[0],
                    groups.sizes[1], groups.sizes[2], launch.dynamic_local_size);
                return Status::Unsupported;
            }
            return GridLaunch{static_cast<const LoadedKernel*>(launch.kernel)->function,
                              narrow(fitting->counts),
                              narrow(fitting->sizes),
                              launch.argument,
                              launch.argument_size,
                              static_cast<std::uint32_t>(launch.dynamic_local_size)};
        }
    } // namespace

    Result<GridLaunch> grid_launch_of(const Runtime::KernelLaunch& launch,
                                      const Runtime::GridLimits& limits)
    {
        const Result<GridLaunch> grid = sized_launch(launch, limits);
        if (!grid || grid.value().is_empty())
        {
            return grid;
        }
        const auto& kernel = *static_cast<const LoadedKernel*>(launch.kernel);
        if (kernel.argument_size && *kernel.argument_size != launch.argument_size)
        {
            SY_LOG_ERROR(K_GPU_DRIVER_LOG_CATEGORY,
                         "the kernel takes {} bytes on the device and the host gives it {}, so the "
                         "two were compiled from different sources; the launch is refused",
                         *kernel.argument_size, launch.argument_size);
            return Status::BackendFailure;
        }
        return grid;
    }

    Result<GridLaunch> one_group_of(const Runtime::KernelLaunch& launch,
                                    const Runtime::GridLimits& limits)
    {
        Runtime::KernelLaunch one_group = launch;
        one_group.global_range = launch.local_range;
        return sized_launch(one_group, limits);
    }
} // namespace SushiSYCL::GpuBackend

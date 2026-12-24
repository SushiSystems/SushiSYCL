/**************************************************************************/
/* group_launch.cpp                                                       */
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
 * @file group_launch.cpp
 * @brief Turns a program's launch into a command of the runtime.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#include "group_launch.hpp"

#include <cstdint>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "queues_log_category.hpp"

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns how many work-groups @p launch has.
        /// @pre It has work-groups, and their size divides the range.
        std::uint64_t group_count_of(const Runtime::KernelLaunch& launch) noexcept
        {
            std::uint64_t count = 1;
            for (std::size_t dimension = 0; dimension < launch.global_range.size(); ++dimension)
            {
                count *= launch.global_range[dimension] / launch.local_range[dimension];
            }
            return count;
        }
    } // namespace

    Runtime::KernelLaunch kernel_launch_of(const LaunchRequest& request,
                                           Runtime::KernelHandle kernel) noexcept
    {
        const auto& global = request.global_size.counts;
        const auto& local = request.local_size.counts;
        Runtime::KernelLaunch launch;
        launch.kernel = kernel;
        launch.argument = request.argument;
        launch.argument_size = request.argument_size;
        launch.argument_alignment = request.argument_alignment;
        launch.global_range = {global[0], global[1], global[2]};
        launch.local_range = {local[0], local[1], local[2]};
        launch.dynamic_local_size = request.dynamic_local_size;
        return launch;
    }

    Result<Runtime::CooperativeLaunchCapability*>
    find_cooperation(Runtime::Context& context, const Runtime::KernelLaunch& launch)
    {
        auto* const cooperation = context.capability<Runtime::CooperativeLaunchCapability>();
        if (cooperation == nullptr)
        {
            return Status::Unsupported;
        }
        if (!Runtime::has_work_groups(launch))
        {
            return Status::InvalidGroupSize;
        }
        const Result<std::uint64_t> most = cooperation->most_groups(launch);
        if (!most)
        {
            return most.status();
        }
        if (const std::uint64_t count = group_count_of(launch); count > most.value())
        {
            SY_LOG_ERROR(K_QUEUES_LOG_CATEGORY,
                         "a kernel whose groups wait for each other is launched with {} groups and "
                         "the device runs {} of them at once; the launch is refused",
                         count, most.value());
            return Status::InvalidGroupSize;
        }
        return cooperation;
    }
} // namespace SushiSYCL::Api

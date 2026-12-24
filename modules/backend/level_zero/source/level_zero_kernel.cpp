/**************************************************************************/
/* level_zero_kernel.cpp                                                  */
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
 * @file level_zero_kernel.cpp
 * @brief Creates kernels and launches them with their arguments.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_kernel.hpp"

#include <algorithm>
#include <cstddef>
#include <string>

#include "level_zero_errors.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    namespace
    {
        /// @brief Returns the groups of @p launch in the order of the driver.
        GroupCount group_count_of(const GpuBackend::GridLaunch& launch) noexcept
        {
            return {launch.counts[2], launch.counts[1], launch.counts[0]};
        }
    } // namespace

    Result<std::unique_ptr<LevelZeroKernel>>
    LevelZeroKernel::create(const LevelZeroApi& api, void* module, std::string_view name)
    {
        const std::string terminated(name);
        KernelDescription description;
        description.name = terminated.c_str();
        std::unique_ptr<LevelZeroKernel> kernel(new LevelZeroKernel(api, nullptr));
        Status status =
            checked("zeKernelCreate", api.kernel_create(module, &description, &kernel->kernel_));
        if (status == Status::Ok)
        {
            status = kernel->prepare();
        }
        if (status != Status::Ok)
        {
            return status;
        }
        return kernel;
    }

    LevelZeroKernel::LevelZeroKernel(const LevelZeroApi& api, void* kernel) noexcept
        : api_(api), kernel_(kernel)
    {
    }

    LevelZeroKernel::~LevelZeroKernel()
    {
        if (kernel_ != nullptr)
        {
            static_cast<void>(checked("zeKernelDestroy", api_.kernel_destroy(kernel_)));
        }
    }

    Status LevelZeroKernel::prepare()
    {
        const Status status = checked("zeKernelSetIndirectAccess",
                                      api_.kernel_set_indirect_access(kernel_, K_REACH_ALL_USM));
        if (status != Status::Ok)
        {
            return status;
        }
        KernelProperties properties;
        const Status asked =
            checked("zeKernelGetProperties", api_.kernel_get_properties(kernel_, &properties));
        // The front end adds a second argument to a kernel that uses dynamic local memory.
        has_local_argument_ = properties.argument_count > 1;
        return asked;
    }

    Status LevelZeroKernel::launch(void* list, const GpuBackend::GridLaunch& launch)
    {
        const std::lock_guard lock(mutex_);
        const Status status = set_up(launch);
        if (status != Status::Ok)
        {
            return status;
        }
        const GroupCount groups = group_count_of(launch);
        return checked("zeCommandListAppendLaunchKernel",
                       api_.list_launch(list, kernel_, &groups, nullptr, 0, nullptr));
    }

    Result<Runtime::KernelFacts> LevelZeroKernel::describe() const
    {
        KernelLargestGroup largest;
        KernelPreferredGroupSize preferred;
        preferred.next = &largest;
        KernelProperties properties;
        properties.next = &preferred;
        const Status status =
            checked("zeKernelGetProperties", api_.kernel_get_properties(kernel_, &properties));
        if (status != Status::Ok)
        {
            return status;
        }
        Runtime::KernelFacts facts;
        facts.largest_group = largest.items;
        facts.group_multiple = preferred.multiple;
        facts.largest_sub_group = properties.largest_sub_group;
        facts.private_bytes = properties.private_bytes;
        return facts;
    }

    Result<std::uint64_t> LevelZeroKernel::resident_groups(const GpuBackend::GridLaunch& launch)
    {
        const std::lock_guard lock(mutex_);
        const Status status = set_groups(launch);
        if (status != Status::Ok)
        {
            return status;
        }
        std::uint32_t count = 0;
        const Status asked = checked("zeKernelSuggestMaxCooperativeGroupCount",
                                     api_.kernel_suggest_cooperative_groups(kernel_, &count));
        if (asked != Status::Ok)
        {
            return asked;
        }
        return std::uint64_t{count};
    }

    Status LevelZeroKernel::launch_together(void* list, const GpuBackend::GridLaunch& launch)
    {
        const std::lock_guard lock(mutex_);
        const Status status = set_up(launch);
        if (status != Status::Ok)
        {
            return status;
        }
        const GroupCount groups = group_count_of(launch);
        return checked("zeCommandListAppendLaunchCooperativeKernel",
                       api_.list_launch_cooperative(list, kernel_, &groups, nullptr, 0, nullptr));
    }

    Status LevelZeroKernel::set_up(const GpuBackend::GridLaunch& launch)
    {
        const Status grouped = set_groups(launch);
        if (grouped != Status::Ok)
        {
            return grouped;
        }
        return checked("zeKernelSetArgumentValue",
                       api_.kernel_set_argument(kernel_, 0, launch.argument_size, launch.argument));
    }

    Status LevelZeroKernel::set_groups(const GpuBackend::GridLaunch& launch)
    {
        const Status sized = checked(
            "zeKernelSetGroupSize",
            api_.kernel_set_group_size(kernel_, launch.sizes[2], launch.sizes[1], launch.sizes[0]));
        if (sized != Status::Ok || !has_local_argument_)
        {
            return sized;
        }
        // Local memory is an argument with a size and no value, and the size is never 0.
        const std::size_t local_bytes = std::max<std::size_t>(launch.dynamic_local_size, 1);
        return checked("zeKernelSetArgumentValue",
                       api_.kernel_set_argument(kernel_, 1, local_bytes, nullptr));
    }
} // namespace SushiSYCL::LevelZeroBackend

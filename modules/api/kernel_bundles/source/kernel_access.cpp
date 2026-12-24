/**************************************************************************/
/* kernel_access.cpp                                                      */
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
 * @file kernel_access.cpp
 * @brief Answers the questions of a program about its kernels.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/kernel_access.hpp>

#include <algorithm>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/kernel_loader.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/group_progress/cooperative_launch.hpp>
#include <SushiSYCL/kernel_registry/kernel_names.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/runtime_root/process_runtime.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        using Runtime::KernelFacts;

        /// @brief Holds a kernel that is ready to run.
        struct ReadyKernel
        {
                Runtime::Context* context;    /**< Runs it. */
                Runtime::KernelHandle handle; /**< Names it there. */
        };

        /// @brief Returns @p kernel, ready for @p device.
        Result<ReadyKernel> ready_kernel(KernelReference kernel, DeviceHandle device)
        {
            const Result<Runtime::Context*> context = device->context();
            if (!context)
            {
                return context.status();
            }
            const Result<Runtime::KernelHandle> handle = Runtime::process_runtime().kernels().find(
                *kernel->slot, device->position(), *context.value());
            if (!handle)
            {
                return handle.status();
            }
            return ReadyKernel{context.value(), handle.value()};
        }

        /// @brief Returns what the backend tells about @p kernel, and the answers of @p device where
        /// it tells nothing.
        Result<KernelFacts> facts_of(const ReadyKernel& kernel, const Runtime::Device& device)
        {
            const Result<KernelFacts> told = kernel.context->kernels().describe(kernel.handle);
            const Result<std::uint64_t> group =
                Runtime::ask(device, Runtime::K_MAX_WORK_GROUP_SIZE);
            const Result<std::vector<std::uint64_t>> sub_groups =
                Runtime::ask(device, Runtime::K_SUB_GROUP_SIZES);
            if (!told || !group || !sub_groups)
            {
                return !told ? told.status() : !group ? group.status() : sub_groups.status();
            }
            KernelFacts facts = told.value();
            if (facts.largest_group == 0 || facts.largest_group > group.value())
            {
                facts.largest_group = group.value();
            }
            if (facts.largest_sub_group == 0)
            {
                const std::vector<std::uint64_t>& sizes = sub_groups.value();
                facts.largest_sub_group = sizes.empty() ? 1 : *std::ranges::max_element(sizes);
            }
            if (facts.group_multiple == 0)
            {
                facts.group_multiple = facts.largest_sub_group;
            }
            return facts;
        }

        /// @brief Returns how many groups like @p group of @p kernel run at once.
        Result<std::uint64_t> groups_at_once(const ReadyKernel& kernel,
                                             const Runtime::Device& device, const GroupShape& group)
        {
            auto* const cooperation =
                kernel.context->capability<Runtime::CooperativeLaunchCapability>();
            const Result<KernelFacts> facts = facts_of(kernel, device);
            if (cooperation == nullptr || !facts)
            {
                return cooperation == nullptr ? Result<std::uint64_t>(std::uint64_t{0})
                                              : Result<std::uint64_t>(facts.status());
            }
            const auto& size = group.size.counts;
            if (size[0] * size[1] * size[2] > facts.value().largest_group)
            {
                return std::uint64_t{0};
            }
            Runtime::KernelLaunch launch;
            launch.kernel = kernel.handle;
            launch.local_range = {size[0], size[1], size[2]};
            launch.dynamic_local_size = group.local_bytes;
            return cooperation->most_groups(launch);
        }
    } // namespace

    Status find_kernel(const char* type_name, const void* source, KernelReference& kernel) noexcept
    {
        return at_boundary("the search for a kernel",
                           [&]
                           {
                               const Result<KernelReference> found =
                                   Runtime::process_runtime().kernel_names().find(type_name,
                                                                                  source);
                               kernel = found ? found.value() : nullptr;
                               return found.status();
                           });
    }

    Status list_kernels(KernelRoom room, std::size_t& count) noexcept
    {
        return at_boundary("a list of kernels",
                           [&]
                           {
                               const std::vector<KernelReference> kernels =
                                   Runtime::process_runtime().kernel_names().all();
                               count = kernels.size();
                               std::copy_n(kernels.begin(), std::min(count, room.capacity),
                                           room.kernels);
                               return Status::Ok;
                           });
    }

    Status load_kernel(KernelReference kernel, DeviceHandle device) noexcept
    {
        return at_boundary("the load of a kernel",
                           [&]
                           {
                               return ready_kernel(kernel, device).status();
                           });
    }

    Status describe_kernel(KernelReference kernel, DeviceHandle device,
                           Runtime::KernelFacts& facts) noexcept
    {
        return at_boundary("a query of a kernel",
                           [&]
                           {
                               const Result<ReadyKernel> ready = ready_kernel(kernel, device);
                               if (!ready)
                               {
                                   return ready.status();
                               }
                               const Result<KernelFacts> known =
                                   facts_of(ready.value(), device->device());
                               facts = known ? known.value() : KernelFacts{};
                               return known.status();
                           });
    }

    Status count_groups_at_once(KernelReference kernel, DeviceHandle device,
                                const GroupShape& group, std::uint64_t& count) noexcept
    {
        return at_boundary("a query of a kernel",
                           [&]
                           {
                               count = 0;
                               const Result<ReadyKernel> ready = ready_kernel(kernel, device);
                               if (!ready)
                               {
                                   return ready.status() == Status::Unsupported ? Status::Ok
                                                                                : ready.status();
                               }
                               const Result<std::uint64_t> known =
                                   groups_at_once(ready.value(), device->device(), group);
                               count = known ? known.value() : 0;
                               return known.status();
                           });
    }
} // namespace SushiSYCL::Api

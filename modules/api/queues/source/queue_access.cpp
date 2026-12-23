/**************************************************************************/
/* queue_access.cpp                                                       */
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
 * @file queue_access.cpp
 * @brief Makes the queues of a program and gives them its commands.
 * @author Mustafa Garip
 */

#include <SushiSYCL/queues/queue_access.hpp>

#include <algorithm>
#include <cstdint>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/backend_interface/group_limits.hpp>
#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/runtime_root/process_runtime.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>
#include <SushiSYCL/shared_queue/empty_command.hpp>
#include <SushiSYCL/shared_queue/retired_queues.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns the place where the queues of the process finish; it is never destroyed,
        /// as the runtime behind them is not.
        RetiredQueues& retired_queues()
        {
            static RetiredQueues* const queues = new RetiredQueues;
            return *queues;
        }

        /// @brief Returns how large the work-groups of @p device may be, as far as it says so.
        Runtime::GroupLimits group_limits_of(const Runtime::Device& device)
        {
            Runtime::GroupLimits limits;
            const Result<std::uint64_t> items =
                Runtime::ask(device, Runtime::K_MAX_WORK_GROUP_SIZE);
            const Result<std::vector<std::uint64_t>> sizes =
                Runtime::ask(device, Runtime::K_MAX_WORK_ITEM_SIZES);
            if (items)
            {
                limits.items = items.value();
            }
            if (sizes && sizes.value().size() == limits.sizes.size())
            {
                std::ranges::copy(sizes.value(), limits.sizes.begin());
            }
            return limits;
        }
    } // namespace

    Status create_queue(DeviceHandle device, bool is_in_order, const QueueCallbacks& callbacks,
                        SharedQueue*& queue) noexcept
    {
        return at_boundary("a new queue",
                           [&]
                           {
                               const Result<Runtime::Context*> context = device->context();
                               if (!context)
                               {
                                   return context.status();
                               }
                               RetiredQueues& retired = retired_queues();
                               retired.collect();
                               const Result<SharedQueue*> created = SharedQueue::create(
                                   {context.value(), device->backend().number(), device->position(),
                                    group_limits_of(device->device())},
                                   is_in_order ? QueueOrder::InOrder : QueueOrder::OutOfOrder,
                                   callbacks, retired);
                               queue = created ? created.value() : nullptr;
                               return created.status();
                           });
    }

    Status issue_launch(SharedQueue& queue, const LaunchRequest& request,
                        const Dependencies& dependencies, EventTicket& ticket) noexcept
    {
        return at_boundary("a launch",
                           [&]
                           {
                               const QueueDevice& device = queue.device();
                               const Result<Runtime::KernelHandle> kernel =
                                   Runtime::process_runtime().kernels().find(
                                       *request.kernel, device.position, *device.context);
                               if (!kernel)
                               {
                                   return kernel.status();
                               }
                               const auto& global = request.global_size.counts;
                               const auto& local = request.local_size.counts;
                               Runtime::KernelLaunch launch;
                               launch.kernel = kernel.value();
                               launch.argument = request.argument;
                               launch.argument_size = request.argument_size;
                               launch.argument_alignment = request.argument_alignment;
                               launch.global_range = {global[0], global[1], global[2]};
                               launch.local_range = {local[0], local[1], local[2]};
                               launch.dynamic_local_size = request.dynamic_local_size;
                               if (!Runtime::has_fitting_groups(launch, device.groups))
                               {
                                   return Status::InvalidGroupSize;
                               }
                               return queue.issue(Runtime::LaunchCommand{launch}, dependencies,
                                                  ticket);
                           });
    }

    Status issue_copy(SharedQueue& queue, void* destination, const void* source, std::size_t size,
                      const Dependencies& dependencies, EventTicket& ticket) noexcept
    {
        return at_boundary("a copy",
                           [&]
                           {
                               return queue.issue(Runtime::CopyCommand{destination, source, size},
                                                  dependencies, ticket);
                           });
    }

    Status issue_set(SharedQueue& queue, void* destination, SetElement element, std::size_t count,
                     const Dependencies& dependencies, EventTicket& ticket) noexcept
    {
        return at_boundary("a fill",
                           [&]
                           {
                               return queue.issue(Runtime::SetCommand{destination,
                                                                      {element.bits, element.size},
                                                                      count},
                                                  dependencies, ticket);
                           });
    }

    Status issue_nothing(SharedQueue& queue, const Dependencies& dependencies,
                         EventTicket& ticket) noexcept
    {
        return at_boundary("an empty command",
                           [&]
                           {
                               return queue.issue(EmptyCommand{}, dependencies, ticket);
                           });
    }
} // namespace SushiSYCL::Api

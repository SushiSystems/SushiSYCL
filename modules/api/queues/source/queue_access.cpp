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
#include <memory>
#include <utility>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/backend_interface/group_limits.hpp>
#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/device_info/core_aspects.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/external_resources/semaphore_commands.hpp>
#include <SushiSYCL/graph/graph_launch_command.hpp>
#include <SushiSYCL/graph_recording/queue_recorder.hpp>
#include <SushiSYCL/group_progress/cooperative_launch_commands.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/runtime_root/process_runtime.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>
#include <SushiSYCL/shared_queue/empty_command.hpp>
#include <SushiSYCL/shared_graphs/shared_executable.hpp>
#include <SushiSYCL/shared_queue/requested_launch.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status_name.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>
#include <SushiSYCL/usm/queue_scratch.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

#include "group_launch.hpp"
#include "lent_launch.hpp"
#include "met_needs.hpp"
#include "program_task.hpp"
#include "queues_log_category.hpp"
#include "row_copy.hpp"
#include "timed_commands.hpp"

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns the place where the queues of the process finish; it is never destroyed,
        /// as the runtime behind them is not.
        RetiredObjects& retired_queues()
        {
            static RetiredObjects* const queues = new RetiredObjects;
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

        /// @brief Returns how @p device wants a range to be cut, as far as it says so.
        RangeDivision range_division_of(const Runtime::Device& device)
        {
            RangeDivision division;
            const Result<std::uint64_t> size = Runtime::ask(device, Runtime::K_RANGE_GROUP_SIZE);
            const Result<std::uint64_t> count = Runtime::ask(device, Runtime::K_RANGE_GROUP_COUNT);
            if (size && count)
            {
                division = {size.value(), count.value()};
            }
            return division;
        }

        /// @brief Returns whether kernels on @p device work in the memory the host uses, whoever
        /// allocated it.
        bool shares_host_memory(const Runtime::Device& device)
        {
            const Result<bool> is_unified = Runtime::ask(device, Runtime::K_HOST_UNIFIED_MEMORY);
            const Result<bool> takes_any = Runtime::ask(device, Runtime::K_ASPECT_USM_SYSTEM);
            return is_unified && is_unified.value() && takes_any && takes_any.value();
        }

        /// @brief Returns how a queue made for @p request treats its commands.
        QueueSettings settings_of(const QueueRequest& request) noexcept
        {
            return {request.is_in_order ? QueueOrder::InOrder : QueueOrder::OutOfOrder,
                    request.is_timed ? Runtime::MarkerTiming::Timed
                                     : Runtime::MarkerTiming::Untimed,
                    request.only_records};
        }
    } // namespace

    Status create_queue(DeviceHandle device, const QueueRequest& request,
                        const QueueCallbacks& callbacks, SharedQueue*& queue) noexcept
    {
        return at_boundary("a new queue",
                           [&]
                           {
                               const Result<Runtime::Context*> context = device->context();
                               if (!context)
                               {
                                   return context.status();
                               }
                               const Result<Runtime::UsmHeap*> heap = device->memory();
                               if (!heap)
                               {
                                   return heap.status();
                               }
                               RetiredObjects& retired = retired_queues();
                               retired.collect();
                               const Result<SharedQueue*> created = SharedQueue::create(
                                   {context.value(), heap.value(), device->backend().number(),
                                    device->position(), group_limits_of(device->device()),
                                    range_division_of(device->device()),
                                    shares_host_memory(device->device()), &device->device()},
                                   settings_of(request), callbacks, retired);
                               queue = created ? created.value() : nullptr;
                               return created.status();
                           });
    }

    RangeDivision range_division_of(const SharedQueue& queue) noexcept
    {
        return queue.device().division;
    }

    Status issue_launch(SharedQueue& queue, const LaunchRequest& request,
                        const Dependencies& dependencies, EventTicket& ticket,
                        CommandTimes*& times) noexcept
    {
        return at_boundary(
            "a launch",
            [&]
            {
                const QueueDevice& device = queue.device();
                const Status met = request.device_needs == nullptr
                                       ? Status::Ok
                                       : check_needs(*device.device, *request.device_needs);
                if (met != Status::Ok)
                {
                    return met;
                }
                const Result<Runtime::KernelHandle> kernel =
                    Runtime::process_runtime().kernels().find(*request.kernel, device.position,
                                                              *device.context);
                if (!kernel)
                {
                    SY_LOG_ERROR(K_QUEUES_LOG_CATEGORY,
                                 "the kernel {} cannot run on device {}: {}; the launch is refused",
                                 request.kernel->name, device.position,
                                 status_name(kernel.status()));
                    return kernel.status();
                }
                const Runtime::KernelLaunch launch = kernel_launch_of(request, kernel.value());
                if (!Runtime::has_fitting_groups(launch, device.groups))
                {
                    return Status::InvalidGroupSize;
                }
                if (!request.runs_together)
                {
                    return issue_through(
                        queue,
                        [&](auto& lane, auto& scratch) -> Status
                        {
                            return issue_lent(request, lane, scratch,
                                              Runtime::LaunchCommand{launch});
                        },
                        dependencies, ticket, times);
                }
                const Result<Runtime::CooperativeLaunchCapability*> cooperation =
                    find_cooperation(*device.context, launch);
                if (!cooperation)
                {
                    return cooperation.status();
                }
                return issue_through(
                    queue,
                    [&](Runtime::InOrderQueue& lane, Runtime::QueueScratch& scratch)
                    {
                        return issue_lent(
                            request, lane, scratch,
                            Runtime::CooperativeLaunchCommand{*cooperation.value(), launch});
                    },
                    dependencies, ticket, times);
            });
    }

    Status issue_copy(SharedQueue& queue, void* destination, const void* source, std::size_t size,
                      const Dependencies& dependencies, EventTicket& ticket,
                      CommandTimes*& times) noexcept
    {
        return at_boundary("a copy",
                           [&]
                           {
                               return issue_command(queue,
                                                    Runtime::CopyCommand{destination, source, size},
                                                    dependencies, ticket, times);
                           });
    }

    Status issue_row_copy(SharedQueue& queue, void* destination, const ByteRows& destination_rows,
                          const void* source, const ByteRows& source_rows,
                          const Dependencies& dependencies, EventTicket& ticket,
                          CommandTimes*& times) noexcept
    {
        return at_boundary("a copy of rows",
                           [&]
                           {
                               const RowCopy copy(destination, destination_rows, source,
                                                  source_rows);
                               return issue_through(
                                   queue,
                                   [&copy](auto& lane, auto& /*scratch*/) -> Status
                                   {
                                       return copy.issue(lane);
                                   },
                                   dependencies, ticket, times);
                           });
    }

    Status issue_set(SharedQueue& queue, void* destination, SetElement element, std::size_t count,
                     const Dependencies& dependencies, EventTicket& ticket,
                     CommandTimes*& times) noexcept
    {
        return at_boundary(
            "a fill",
            [&]
            {
                return issue_command(
                    queue, Runtime::SetCommand{destination, {element.bits, element.size}, count},
                    dependencies, ticket, times);
            });
    }

    Status issue_host_task(SharedQueue& queue, const HostTaskRequest& request,
                           const Dependencies& dependencies, EventTicket& ticket,
                           CommandTimes*& times) noexcept
    {
        ProgramTask task(request);
        return at_boundary("a host task",
                           [&]
                           {
                               return issue_host_task(queue,
                                                      Runtime::process_runtime().host_tasks(),
                                                      std::move(task), dependencies, ticket, times);
                           });
    }

    Status issue_nothing(SharedQueue& queue, const Dependencies& dependencies, EventTicket& ticket,
                         CommandTimes*& times) noexcept
    {
        return at_boundary("an empty command",
                           [&]
                           {
                               return issue_command(queue, EmptyCommand{}, dependencies, ticket,
                                                    times);
                           });
    }

    bool runs_in_order(const SharedQueue& queue) noexcept
    {
        return queue.is_in_order();
    }

    Status issue_semaphore(SharedQueue& queue, const SemaphoreUse& use,
                           const Dependencies& dependencies, EventTicket& ticket,
                           CommandTimes*& times) noexcept
    {
        return at_boundary(
            "the use of a semaphore",
            [&]
            {
                auto* const semaphores =
                    queue.device().context->capability<Runtime::ExternalSemaphoreCapability>();
                if (semaphores == nullptr)
                {
                    return Status::Unsupported;
                }
                const Runtime::ImportedSemaphore semaphore{use.semaphore};
                return use.action == SemaphoreAction::Wait
                           ? issue_on_device(
                                 queue,
                                 Runtime::SemaphoreWaitCommand{*semaphores, semaphore, use.value},
                                 dependencies, ticket, times)
                           : issue_on_device(
                                 queue,
                                 Runtime::SemaphoreSignalCommand{*semaphores, semaphore, use.value},
                                 dependencies, ticket, times);
            });
    }

    Status issue_graph(SharedQueue& queue, SharedExecutable& graph,
                       const Dependencies& dependencies, EventTicket& ticket,
                       CommandTimes*& times) noexcept
    {
        return at_boundary("a launch of a graph",
                           [&]
                           {
                               return graph.launch_on(
                                   queue, dependencies, ticket,
                                   [&](const Runtime::GraphLaunchCommand& command,
                                       const Dependencies& behind, EventTicket& given)
                                   {
                                       return issue_on_device(queue, command, behind, given, times);
                                   });
                           });
    }

    Status issue_barrier(SharedQueue& queue, BarrierKind kind, const Dependencies& dependencies,
                         EventTicket& ticket, CommandTimes*& times) noexcept
    {
        const BarrierReach reach = kind == BarrierKind::BehindEverything
                                       ? BarrierReach::Everything
                                       : BarrierReach::Dependencies;
        return at_boundary(
            "a barrier",
            [&]
            {
                if (const std::shared_ptr<QueueRecorder> recorder = queue.recorder())
                {
                    times = nullptr;
                    return recorder->block(reach == BarrierReach::Everything, dependencies, ticket);
                }
                return issue_timed(
                    queue,
                    [&](const auto& give)
                    {
                        return queue.block_through(give, reach, dependencies, ticket);
                    },
                    [](Runtime::InOrderQueue& lane, Runtime::QueueScratch& /*scratch*/)
                    {
                        return lane.issue(EmptyCommand{});
                    },
                    times);
            });
    }
} // namespace SushiSYCL::Api

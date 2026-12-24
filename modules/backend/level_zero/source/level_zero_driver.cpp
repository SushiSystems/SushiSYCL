/**************************************************************************/
/* level_zero_driver.cpp                                                  */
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
 * @file level_zero_driver.cpp
 * @brief Calls Level Zero for one open GPU.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_driver.hpp"

#include <algorithm>
#include <limits>
#include <new>
#include <utility>

#include <SushiSYCL/level_zero/level_zero_status.hpp>
#include <SushiSYCL/level_zero/usable_spirv.hpp>

#include "command_stream.hpp"
#include "importable_kinds.hpp"
#include "level_zero_errors.hpp"
#include "level_zero_module.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    using GpuBackend::EventHandle;
    using GpuBackend::FunctionHandle;
    using GpuBackend::handle_of;
    using GpuBackend::ModuleHandle;
    using GpuBackend::object_of;
    using GpuBackend::StreamHandle;

    namespace
    {
        /// @brief Is the event of a marker: the use of its last record, or none.
        struct MarkerEvent
        {
                Runtime::MarkerTiming timing;  /**< Says whether it keeps its time. */
                EventPool* pool = nullptr;     /**< Gives its uses. */
                std::shared_ptr<EventUse> use; /**< Is null until the marker is recorded. */
        };

        /// @brief Returns the stream @p handle names.
        CommandStream& stream_of(StreamHandle handle) noexcept
        {
            return *object_of<CommandStream*>(handle);
        }

        /// @brief Returns the marker's event @p handle names.
        MarkerEvent& event_of(EventHandle handle) noexcept
        {
            return *object_of<MarkerEvent*>(handle);
        }

        /// @brief Is a group of engines of a device.
        struct QueueGroup
        {
                std::uint32_t ordinal = 0; /**< Is its place among the groups. */
                std::uint32_t flags = 0;   /**< Says what its engines do. */
        };

        /// @brief Finds the first group of engines of @p device that computes.
        Result<QueueGroup> find_queue_group(const LevelZeroApi& api, void* device)
        {
            std::uint32_t count = 0;
            Status status = checked("zeDeviceGetCommandQueueGroupProperties",
                                    api.device_get_queue_groups(device, &count, nullptr));
            std::vector<QueueGroupProperties> groups(status == Status::Ok ? count : 0);
            if (status == Status::Ok)
            {
                status = checked("zeDeviceGetCommandQueueGroupProperties",
                                 api.device_get_queue_groups(device, &count, groups.data()));
            }
            if (status != Status::Ok)
            {
                return status;
            }
            const auto found =
                std::ranges::find_if(groups,
                                     [](const QueueGroupProperties& group)
                                     {
                                         return (group.flags & K_GROUP_COMPUTES) != 0;
                                     });
            if (found == groups.end())
            {
                return Status::Unsupported;
            }
            return QueueGroup{static_cast<std::uint32_t>(found - groups.begin()), found->flags};
        }
    } // namespace

    Result<std::unique_ptr<GpuBackend::GpuDriver>>
    LevelZeroDriver::open(std::shared_ptr<LevelZeroContext> context, void* device)
    {
        const LevelZeroApi& api = context->api();
        const Result<QueueGroup> queue_group = find_queue_group(api, device);
        if (!queue_group)
        {
            return queue_group.status();
        }
        DeviceProperties properties;
        DeviceComputeProperties compute;
        Status status =
            checked("zeDeviceGetProperties", api.device_get_properties(device, &properties));
        if (status == Status::Ok)
        {
            status = checked("zeDeviceGetComputeProperties",
                             api.device_get_compute_properties(device, &compute));
        }
        if (status != Status::Ok)
        {
            return status;
        }
        constexpr std::uint64_t K_NO_LIMIT = ~std::uint64_t{0};
        Traits traits;
        traits.queue_group = queue_group.value().ordinal;
        traits.launches_together = (queue_group.value().flags & K_GROUP_COOPERATES) != 0;
        traits.clock = {std::max<std::uint64_t>(properties.timer_frequency, 1),
                        properties.timer_bits};
        traits.limits.counts = {compute.group_counts[2], compute.group_counts[1],
                                compute.group_counts[0]};
        traits.limits.items = {K_NO_LIMIT, K_NO_LIMIT, K_NO_LIMIT};
        traits.imports_memory = !importable_memory(api, device).empty();
        traits.imports_semaphores = !importable_semaphores(api, context->driver()).empty();
        return std::unique_ptr<GpuBackend::GpuDriver>(
            new LevelZeroDriver(std::move(context), device, traits));
    }

    LevelZeroDriver::LevelZeroDriver(std::shared_ptr<LevelZeroContext> context, void* device,
                                     const Traits& traits) noexcept
        : context_(std::move(context)),
          api_(context_->api()),
          device_(device),
          traits_(traits),
          external_memory_(context_, device),
          external_semaphores_(context_, device)
    {
    }

    Runtime::GridLimits LevelZeroDriver::grid_limits() const noexcept
    {
        return traits_.limits;
    }

    Result<StreamHandle> LevelZeroDriver::create_stream()
    {
        QueueDescription description;
        description.ordinal = traits_.queue_group;
        description.flags = K_QUEUE_IN_ORDER;
        description.mode = K_QUEUE_ASYNCHRONOUS;
        void* list = nullptr;
        const Status status =
            checked("zeCommandListCreateImmediate",
                    api_.list_create_immediate(context_->handle(), device_, &description, &list));
        if (status != Status::Ok)
        {
            return status;
        }
        auto* const stream = new (std::nothrow) CommandStream(api_, context_->events(), list);
        if (stream == nullptr)
        {
            static_cast<void>(checked("zeCommandListDestroy", api_.list_destroy(list)));
            return Status::OutOfHostMemory;
        }
        return handle_of<StreamHandle>(stream);
    }

    void LevelZeroDriver::destroy_stream(StreamHandle stream) noexcept
    {
        delete object_of<CommandStream*>(stream);
    }

    Status LevelZeroDriver::synchronise(StreamHandle stream)
    {
        return stream_of(stream).synchronise();
    }

    Status LevelZeroDriver::launch(StreamHandle stream, const GpuBackend::GridLaunch& launch)
    {
        return object_of<LevelZeroKernel*>(launch.kernel)->launch(stream_of(stream).list(), launch);
    }

    Status LevelZeroDriver::copy(StreamHandle stream, void* destination, const void* source,
                                 std::size_t size)
    {
        return checked("zeCommandListAppendMemoryCopy",
                       api_.list_copy(stream_of(stream).list(), destination, source, size, nullptr,
                                      0, nullptr));
    }

    Status LevelZeroDriver::copy_rows(StreamHandle stream, const GpuBackend::RowCopy& rows)
    {
        // A region counts its rows in 32 bits, so more of them take another command.
        constexpr std::size_t K_MOST_ROWS = std::numeric_limits<std::uint32_t>::max();
        for (std::size_t first = 0; first < rows.row_count; first += K_MOST_ROWS)
        {
            CopyRegion region;
            region.width = static_cast<std::uint32_t>(rows.row_size);
            region.height =
                static_cast<std::uint32_t>(std::min(rows.row_count - first, K_MOST_ROWS));
            const Status status = checked(
                "zeCommandListAppendMemoryCopyRegion",
                api_.list_copy_region(
                    stream_of(stream).list(),
                    static_cast<std::byte*>(rows.destination) + first * rows.destination_stride,
                    &region, static_cast<std::uint32_t>(rows.destination_stride), 0,
                    static_cast<const std::byte*>(rows.source) + first * rows.source_stride,
                    &region, static_cast<std::uint32_t>(rows.source_stride), 0, nullptr, 0,
                    nullptr));
            if (status != Status::Ok)
            {
                return status;
            }
        }
        return Status::Ok;
    }

    Status LevelZeroDriver::set(StreamHandle stream, void* destination, Runtime::SetPattern pattern,
                                std::size_t count)
    {
        return checked("zeCommandListAppendMemoryFill",
                       api_.list_fill(stream_of(stream).list(), destination, &pattern.bits,
                                      pattern.size, count * pattern.size, nullptr, 0, nullptr));
    }

    Status LevelZeroDriver::wait_for(StreamHandle stream, EventHandle event)
    {
        const MarkerEvent& marker = event_of(event);
        const Result<bool> reached = is_reached(event);
        if (!reached)
        {
            return reached.status();
        }
        if (reached.value())
        {
            return Status::Ok;
        }
        // A driver's list cannot wait for an event of another driver, so the host does.
        return marker.pool == &context_->events() ? stream_of(stream).wait_for(marker.use)
                                                  : wait(event);
    }

    Status LevelZeroDriver::record(StreamHandle stream, EventHandle event)
    {
        MarkerEvent& marker = event_of(event);
        Result<std::shared_ptr<EventUse>> use = marker.pool->take();
        if (!use)
        {
            return use.status();
        }
        const Status status = stream_of(stream).signal(*use.value(), marker.timing);
        if (status == Status::Ok)
        {
            marker.use = std::move(use.value());
        }
        return status;
    }

    bool LevelZeroDriver::has_cooperative_launch() const noexcept
    {
        return traits_.launches_together;
    }

    Result<std::uint64_t> LevelZeroDriver::resident_groups(const GpuBackend::GridLaunch& launch)
    {
        return object_of<LevelZeroKernel*>(launch.kernel)->resident_groups(launch);
    }

    Status LevelZeroDriver::launch_together(StreamHandle stream,
                                            const GpuBackend::GridLaunch& launch)
    {
        return object_of<LevelZeroKernel*>(launch.kernel)
            ->launch_together(stream_of(stream).list(), launch);
    }

    Result<EventHandle> LevelZeroDriver::create_event(Runtime::MarkerTiming timing)
    {
        const auto* const event = new (std::nothrow) MarkerEvent{timing, &context_->events(), {}};
        if (event == nullptr)
        {
            return Status::OutOfHostMemory;
        }
        return handle_of<EventHandle>(event);
    }

    void LevelZeroDriver::destroy_event(EventHandle event) noexcept
    {
        delete object_of<MarkerEvent*>(event);
    }

    Result<bool> LevelZeroDriver::is_reached(EventHandle event)
    {
        const MarkerEvent& marker = event_of(event);
        if (marker.use == nullptr)
        {
            return true;
        }
        const int error = api_.event_query(marker.use->event);
        if (error == 0 || error == K_NOT_READY)
        {
            return error == 0;
        }
        return checked("zeEventQueryStatus", error);
    }

    Status LevelZeroDriver::wait(EventHandle event)
    {
        const MarkerEvent& marker = event_of(event);
        return marker.use == nullptr
                   ? Status::Ok
                   : checked("zeEventHostSynchronize",
                             api_.event_synchronize(marker.use->event, K_NO_TIME_LIMIT));
    }

    Result<float> LevelZeroDriver::milliseconds_between(EventHandle start, EventHandle end)
    {
        const std::uint64_t from = *event_of(start).use->ticks;
        const std::uint64_t to = *event_of(end).use->ticks;
        return static_cast<float>(traits_.clock.milliseconds(from, to));
    }

    Result<void*> LevelZeroDriver::allocate(Runtime::MemoryKind kind, std::size_t size)
    {
        const DeviceMemoryDescription on_device;
        const HostMemoryDescription on_host;
        void* const context = context_->handle();
        void* pointer = nullptr;
        Status status = Status::Ok;
        switch (kind)
        {
            case Runtime::MemoryKind::Device:
                status = checked("zeMemAllocDevice",
                                 api_.mem_alloc_device(context, &on_device, size, K_ALIGNMENT,
                                                       device_, &pointer));
                break;
            case Runtime::MemoryKind::Shared:
                status = checked("zeMemAllocShared",
                                 api_.mem_alloc_shared(context, &on_device, &on_host, size,
                                                       K_ALIGNMENT, device_, &pointer));
                break;
            case Runtime::MemoryKind::Host:
                status = checked("zeMemAllocHost", api_.mem_alloc_host(context, &on_host, size,
                                                                       K_ALIGNMENT, &pointer));
                break;
        }
        if (status == Status::Ok)
        {
            return pointer;
        }
        // A size above the device's limit for one allocation is told as an unsupported one.
        return status == Status::Unsupported ? Status::OutOfDeviceMemory : status;
    }

    Status LevelZeroDriver::release(Runtime::MemoryKind /*kind*/, void* block)
    {
        return checked("zeMemFree", api_.mem_free(context_->handle(), block));
    }

    bool LevelZeroDriver::has_ordered_memory() const noexcept
    {
        return false;
    }

    Result<void*> LevelZeroDriver::allocate_ordered(StreamHandle /*stream*/, std::size_t /*size*/)
    {
        return Status::Unsupported;
    }

    Status LevelZeroDriver::release_ordered(StreamHandle /*stream*/, void* /*block*/)
    {
        return Status::Unsupported;
    }

    std::vector<GpuBackend::CodeBytes>
    LevelZeroDriver::usable_code(const DeviceImage::Image& image) const
    {
        return usable_spirv(image);
    }

    Result<ModuleHandle> LevelZeroDriver::load_module(GpuBackend::CodeBytes code)
    {
        Result<std::unique_ptr<LevelZeroModule>> module =
            LevelZeroModule::create(api_, context_->handle(), device_, code);
        if (!module)
        {
            return module.status();
        }
        return handle_of<ModuleHandle>(module.value().release());
    }

    void LevelZeroDriver::unload_module(ModuleHandle module) noexcept
    {
        delete object_of<LevelZeroModule*>(module);
    }

    Result<FunctionHandle> LevelZeroDriver::find_function(ModuleHandle module,
                                                          std::string_view name)
    {
        const Result<LevelZeroKernel*> kernel =
            object_of<LevelZeroModule*>(module)->find_kernel(name);
        if (!kernel)
        {
            return kernel.status();
        }
        return handle_of<FunctionHandle>(kernel.value());
    }

    std::optional<std::size_t> LevelZeroDriver::argument_size(FunctionHandle /*function*/)
    {
        return std::nullopt;
    }

    Result<Runtime::KernelFacts> LevelZeroDriver::describe(FunctionHandle function)
    {
        return object_of<LevelZeroKernel*>(function)->describe();
    }

    Runtime::ExternalMemoryCapability* LevelZeroDriver::external_memory() noexcept
    {
        return traits_.imports_memory ? &external_memory_ : nullptr;
    }

    GpuBackend::ExternalSemaphoreCalls* LevelZeroDriver::external_semaphores() noexcept
    {
        return traits_.imports_semaphores ? &external_semaphores_ : nullptr;
    }
} // namespace SushiSYCL::LevelZeroBackend

/**************************************************************************/
/* hip_driver.cpp                                                         */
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
 * @file hip_driver.cpp
 * @brief Calls HIP for one open GPU.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_driver.hpp>

#include <array>
#include <cstdint>
#include <new>
#include <utility>

#include <SushiSYCL/gpu_driver/driver_status.hpp>
#include <SushiSYCL/hip/usable_hip_code.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "hip_errors.hpp"
#include "hip_external_memory.hpp"
#include "hip_external_semaphores.hpp"
#include "hip_log_category.hpp"
#include "hip_open_device.hpp"
#include "hip_peers.hpp"
#include "hip_semaphore_kinds.hpp"
#include "hip_traits.hpp"

namespace SushiSYCL::HipBackend
{
    using GpuBackend::EventHandle;
    using GpuBackend::FunctionHandle;
    using GpuBackend::handle_of;
    using GpuBackend::ModuleHandle;
    using GpuBackend::object_of;
    using GpuBackend::StreamHandle;

    Result<std::unique_ptr<GpuBackend::GpuDriver>>
    HipDriver::open(std::shared_ptr<const HipApi> api, int device)
    {
        Result<std::shared_ptr<const HipOpenDevice>> opened =
            HipOpenDevice::open(std::move(api), device);
        if (!opened)
        {
            return opened.status();
        }
        const HipApi& functions = opened.value()->api();
        Traits traits;
        traits.architecture = read_hip_architecture(functions, device);
        traits.has_memory_pools =
            read_hip_attribute(functions, HipAttribute::HasMemoryPools, device) != 0;
        traits.launches_together =
            read_hip_attribute(functions, HipAttribute::LaunchesTogether, device) != 0;
        traits.compute_units = read_hip_attribute(functions, HipAttribute::ComputeUnits, device);
        traits.imports_semaphores = !hip_semaphore_kinds().empty();
        return std::unique_ptr<GpuBackend::GpuDriver>(
            new HipDriver(std::move(opened).value(), std::move(traits)));
    }

    HipDriver::HipDriver(std::shared_ptr<const HipOpenDevice> device, Traits traits)
        : device_(std::move(device)),
          traits_(std::move(traits)),
          external_memory_(std::make_unique<HipExternalMemory>(device_)),
          external_semaphores_(std::make_unique<HipExternalSemaphores>(device_)),
          peers_(std::make_unique<HipPeers>(device_))
    {
    }

    HipDriver::~HipDriver() = default;

    Runtime::GridLimits HipDriver::grid_limits() const noexcept
    {
        // A launch counts groups and work-items per dimension in 32 bits.
        constexpr std::uint64_t K_LIMIT = 0xffffffff;
        return {{K_LIMIT, K_LIMIT, K_LIMIT}, {K_LIMIT, K_LIMIT, K_LIMIT}};
    }

    Result<StreamHandle> HipDriver::create_stream()
    {
        void* stream = nullptr;
        const Status status =
            device_->call("hipStreamCreateWithFlags", device_->api().stream_create, &stream,
                          K_STREAM_NON_BLOCKING);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<StreamHandle>(stream);
    }

    void HipDriver::destroy_stream(StreamHandle stream) noexcept
    {
        static_cast<void>(device_->call("hipStreamDestroy", device_->api().stream_destroy,
                                        object_of<void*>(stream)));
    }

    Status HipDriver::synchronise(StreamHandle stream)
    {
        return device_->call("hipStreamSynchronize", device_->api().stream_synchronize,
                             object_of<void*>(stream));
    }

    Status HipDriver::launch(StreamHandle stream, const GpuBackend::GridLaunch& launch)
    {
        std::size_t size = launch.argument_size;
        std::array<void*, 5> extra{
            reinterpret_cast<void*>(K_LAUNCH_BUFFER), const_cast<void*>(launch.argument),
            reinterpret_cast<void*>(K_LAUNCH_SIZE), &size, reinterpret_cast<void*>(K_LAUNCH_END)};
        return device_->call("hipModuleLaunchKernel", device_->api().launch_kernel,
                             object_of<void*>(launch.kernel), launch.counts[2], launch.counts[1],
                             launch.counts[0], launch.sizes[2], launch.sizes[1], launch.sizes[0],
                             launch.dynamic_local_size, object_of<void*>(stream),
                             static_cast<void**>(nullptr), extra.data());
    }

    Status HipDriver::copy(StreamHandle stream, void* destination, const void* source,
                           std::size_t size)
    {
        return device_->call("hipMemcpyAsync", device_->api().memcpy_async, destination, source,
                             size, K_COPY_BY_ADDRESS, object_of<void*>(stream));
    }

    Status HipDriver::copy_rows(StreamHandle stream, const GpuBackend::RowCopy& rows)
    {
        return device_->call("hipMemcpy2DAsync", device_->api().memcpy_2d_async, rows.destination,
                             rows.destination_stride, rows.source, rows.source_stride,
                             rows.row_size, rows.row_count, K_COPY_BY_ADDRESS,
                             object_of<void*>(stream));
    }

    Status HipDriver::set(StreamHandle stream, void* destination, Runtime::SetPattern pattern,
                          std::size_t count)
    {
        void* const queue = object_of<void*>(stream);
        switch (pattern.size)
        {
            case 1:
                return device_->call("hipMemsetD8Async", device_->api().memset_d8_async,
                                     destination, static_cast<unsigned char>(pattern.bits), count,
                                     queue);
            case 2:
                return device_->call("hipMemsetD16Async", device_->api().memset_d16_async,
                                     destination, static_cast<unsigned short>(pattern.bits), count,
                                     queue);
            default:
                return device_->call("hipMemsetD32Async", device_->api().memset_d32_async,
                                     destination, static_cast<int>(pattern.bits), count, queue);
        }
    }

    Status HipDriver::wait_for(StreamHandle stream, EventHandle event)
    {
        return device_->call("hipStreamWaitEvent", device_->api().stream_wait_event,
                             object_of<void*>(stream), object_of<void*>(event), 0U);
    }

    Status HipDriver::record(StreamHandle stream, EventHandle event)
    {
        return device_->call("hipEventRecord", device_->api().event_record, object_of<void*>(event),
                             object_of<void*>(stream));
    }

    bool HipDriver::has_cooperative_launch() const noexcept
    {
        return traits_.launches_together;
    }

    Result<std::uint64_t> HipDriver::resident_groups(const GpuBackend::GridLaunch& launch)
    {
        int count = 0;
        const int items = static_cast<int>(launch.sizes[0] * launch.sizes[1] * launch.sizes[2]);
        const Status status = device_->call("hipModuleOccupancyMaxActiveBlocksPerMultiprocessor",
                                            device_->api().occupancy_max_active_blocks, &count,
                                            object_of<void*>(launch.kernel), items,
                                            std::size_t{launch.dynamic_local_size});
        if (status != Status::Ok)
        {
            return status;
        }
        return static_cast<std::uint64_t>(count) * traits_.compute_units;
    }

    Status HipDriver::launch_together(StreamHandle stream, const GpuBackend::GridLaunch& launch)
    {
        void* argument = const_cast<void*>(launch.argument);
        return device_->call("hipModuleLaunchCooperativeKernel",
                             device_->api().launch_cooperative_kernel,
                             object_of<void*>(launch.kernel), launch.counts[2], launch.counts[1],
                             launch.counts[0], launch.sizes[2], launch.sizes[1], launch.sizes[0],
                             launch.dynamic_local_size, object_of<void*>(stream), &argument);
    }

    Result<EventHandle> HipDriver::create_event(Runtime::MarkerTiming timing)
    {
        void* event = nullptr;
        const unsigned flags =
            timing == Runtime::MarkerTiming::Timed ? K_EVENT_TIMED : K_EVENT_UNTIMED;
        const Status status =
            device_->call("hipEventCreateWithFlags", device_->api().event_create, &event, flags);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<EventHandle>(event);
    }

    void HipDriver::destroy_event(EventHandle event) noexcept
    {
        static_cast<void>(device_->call("hipEventDestroy", device_->api().event_destroy,
                                        object_of<void*>(event)));
    }

    Result<bool> HipDriver::is_reached(EventHandle event)
    {
        const Status entered = device_->enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
        const int error = device_->api().event_query(object_of<void*>(event));
        if (error == 0 || error == GpuBackend::K_NOT_READY)
        {
            return error == 0;
        }
        log_hip_error(device_->api(), "hipEventQuery", error);
        return GpuBackend::driver_status(error);
    }

    Status HipDriver::wait(EventHandle event)
    {
        return device_->call("hipEventSynchronize", device_->api().event_synchronize,
                             object_of<void*>(event));
    }

    Result<float> HipDriver::milliseconds_between(EventHandle start, EventHandle end)
    {
        float milliseconds = 0;
        const Status status =
            device_->call("hipEventElapsedTime", device_->api().event_elapsed_time, &milliseconds,
                          object_of<void*>(start), object_of<void*>(end));
        if (status != Status::Ok)
        {
            return status;
        }
        return milliseconds;
    }

    Result<void*> HipDriver::allocate(Runtime::MemoryKind kind, std::size_t size)
    {
        void* pointer = nullptr;
        Status status = Status::Ok;
        switch (kind)
        {
            case Runtime::MemoryKind::Device:
                status = device_->call("hipMalloc", device_->api().malloc_device, &pointer, size);
                break;
            case Runtime::MemoryKind::Shared:
                status = device_->call("hipMallocManaged", device_->api().malloc_managed, &pointer,
                                       size, K_ATTACH_GLOBAL);
                break;
            case Runtime::MemoryKind::Host:
                status = device_->call("hipHostMalloc", device_->api().host_malloc, &pointer, size,
                                       K_HOST_PORTABLE);
                if (status == Status::OutOfDeviceMemory)
                {
                    status = Status::OutOfHostMemory;
                }
                break;
        }
        if (status != Status::Ok)
        {
            return status;
        }
        return pointer;
    }

    Status HipDriver::release(Runtime::MemoryKind kind, void* block)
    {
        return kind == Runtime::MemoryKind::Host
                   ? device_->call("hipHostFree", device_->api().host_free, block)
                   : device_->call("hipFree", device_->api().free_device, block);
    }

    bool HipDriver::has_ordered_memory() const noexcept
    {
        return traits_.has_memory_pools;
    }

    Result<void*> HipDriver::allocate_ordered(StreamHandle stream, std::size_t size)
    {
        void* pointer = nullptr;
        const Status status = device_->call("hipMallocAsync", device_->api().malloc_async, &pointer,
                                            size, object_of<void*>(stream));
        if (status != Status::Ok)
        {
            return status;
        }
        return pointer;
    }

    Status HipDriver::release_ordered(StreamHandle stream, void* block)
    {
        return device_->call("hipFreeAsync", device_->api().free_async, block,
                             object_of<void*>(stream));
    }

    std::vector<GpuBackend::CodeBytes> HipDriver::usable_code(const DeviceImage::Image& image) const
    {
        return usable_hip_code(image, traits_.architecture);
    }

    Result<ModuleHandle> HipDriver::load_module(GpuBackend::CodeBytes code)
    {
        void* module = nullptr;
        const Status status = device_->call("hipModuleLoadData", device_->api().module_load_data,
                                            &module, static_cast<const void*>(code.data()));
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<ModuleHandle>(module);
    }

    void HipDriver::unload_module(ModuleHandle module) noexcept
    {
        static_cast<void>(device_->call("hipModuleUnload", device_->api().module_unload,
                                        object_of<void*>(module)));
    }

    Result<FunctionHandle> HipDriver::find_function(ModuleHandle module, std::string_view name)
    {
        void* function = nullptr;
        const std::string terminated(name);
        const Status status =
            device_->call("hipModuleGetFunction", device_->api().module_get_function, &function,
                          object_of<void*>(module), terminated.c_str());
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<FunctionHandle>(function);
    }

    std::optional<std::size_t> HipDriver::argument_size(FunctionHandle /*function*/)
    {
        return std::nullopt;
    }

    Result<Runtime::KernelFacts> HipDriver::describe(FunctionHandle function)
    {
        int largest_group = 0;
        int private_bytes = 0;
        Status status = device_->call(
            "hipFuncGetAttribute", device_->api().func_get_attribute, &largest_group,
            static_cast<int>(HipFunctionAttribute::GroupItems), object_of<void*>(function));
        if (status == Status::Ok)
        {
            status = device_->call(
                "hipFuncGetAttribute", device_->api().func_get_attribute, &private_bytes,
                static_cast<int>(HipFunctionAttribute::PrivateBytes), object_of<void*>(function));
        }
        if (status != Status::Ok)
        {
            return status;
        }
        Runtime::KernelFacts facts;
        facts.largest_group = static_cast<std::uint64_t>(largest_group);
        facts.private_bytes = static_cast<std::uint64_t>(private_bytes);
        return facts;
    }

    Runtime::ExternalMemoryCapability* HipDriver::external_memory() noexcept
    {
        return external_memory_.get();
    }

    GpuBackend::ExternalSemaphoreCalls* HipDriver::external_semaphores() noexcept
    {
        return traits_.imports_semaphores ? external_semaphores_.get() : nullptr;
    }

    GpuBackend::PeerCalls* HipDriver::peers() noexcept
    {
        return peers_.get();
    }
} // namespace SushiSYCL::HipBackend

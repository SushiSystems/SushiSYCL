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
#include "hip_log_category.hpp"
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
        if (const int error = api->set_device(device); error != 0)
        {
            log_hip_error(*api, "hipSetDevice", error);
            return GpuBackend::driver_status(error);
        }
        Traits traits;
        traits.architecture = read_hip_architecture(*api, device);
        traits.has_memory_pools =
            read_hip_attribute(*api, HipAttribute::HasMemoryPools, device) != 0;
        traits.launches_together =
            read_hip_attribute(*api, HipAttribute::LaunchesTogether, device) != 0;
        traits.compute_units = read_hip_attribute(*api, HipAttribute::ComputeUnits, device);
        return std::unique_ptr<GpuBackend::GpuDriver>(
            new HipDriver(std::move(api), device, std::move(traits)));
    }

    HipDriver::HipDriver(std::shared_ptr<const HipApi> api, int device, Traits traits) noexcept
        : api_(std::move(api)), device_(device), traits_(std::move(traits))
    {
    }

    Status HipDriver::enter() const
    {
        int current = -1;
        if (api_->get_device(&current) == 0 && current == device_)
        {
            return Status::Ok;
        }
        const int error = api_->set_device(device_);
        if (error != 0)
        {
            log_hip_error(*api_, "hipSetDevice", error);
        }
        return GpuBackend::driver_status(error);
    }

    template <typename Function, typename... Arguments>
    Status HipDriver::call(const char* name, Function function, Arguments... arguments) const
    {
        const Status entered = enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
        const int error = function(arguments...);
        if (error != 0)
        {
            log_hip_error(*api_, name, error);
        }
        return GpuBackend::driver_status(error);
    }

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
            call("hipStreamCreateWithFlags", api_->stream_create, &stream, K_STREAM_NON_BLOCKING);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<StreamHandle>(stream);
    }

    void HipDriver::destroy_stream(StreamHandle stream) noexcept
    {
        static_cast<void>(call("hipStreamDestroy", api_->stream_destroy, object_of<void*>(stream)));
    }

    Status HipDriver::synchronise(StreamHandle stream)
    {
        return call("hipStreamSynchronize", api_->stream_synchronize, object_of<void*>(stream));
    }

    Status HipDriver::launch(StreamHandle stream, const GpuBackend::GridLaunch& launch)
    {
        std::size_t size = launch.argument_size;
        std::array<void*, 5> extra{
            reinterpret_cast<void*>(K_LAUNCH_BUFFER), const_cast<void*>(launch.argument),
            reinterpret_cast<void*>(K_LAUNCH_SIZE), &size, reinterpret_cast<void*>(K_LAUNCH_END)};
        return call("hipModuleLaunchKernel", api_->launch_kernel, object_of<void*>(launch.kernel),
                    launch.counts[2], launch.counts[1], launch.counts[0], launch.sizes[2],
                    launch.sizes[1], launch.sizes[0], launch.dynamic_local_size,
                    object_of<void*>(stream), static_cast<void**>(nullptr), extra.data());
    }

    Status HipDriver::copy(StreamHandle stream, void* destination, const void* source,
                           std::size_t size)
    {
        return call("hipMemcpyAsync", api_->memcpy_async, destination, source, size,
                    K_COPY_BY_ADDRESS, object_of<void*>(stream));
    }

    Status HipDriver::copy_rows(StreamHandle stream, const GpuBackend::RowCopy& rows)
    {
        return call("hipMemcpy2DAsync", api_->memcpy_2d_async, rows.destination,
                    rows.destination_stride, rows.source, rows.source_stride, rows.row_size,
                    rows.row_count, K_COPY_BY_ADDRESS, object_of<void*>(stream));
    }

    Status HipDriver::set(StreamHandle stream, void* destination, Runtime::SetPattern pattern,
                          std::size_t count)
    {
        void* const queue = object_of<void*>(stream);
        switch (pattern.size)
        {
            case 1:
                return call("hipMemsetD8Async", api_->memset_d8_async, destination,
                            static_cast<unsigned char>(pattern.bits), count, queue);
            case 2:
                return call("hipMemsetD16Async", api_->memset_d16_async, destination,
                            static_cast<unsigned short>(pattern.bits), count, queue);
            default:
                return call("hipMemsetD32Async", api_->memset_d32_async, destination,
                            static_cast<int>(pattern.bits), count, queue);
        }
    }

    Status HipDriver::wait_for(StreamHandle stream, EventHandle event)
    {
        return call("hipStreamWaitEvent", api_->stream_wait_event, object_of<void*>(stream),
                    object_of<void*>(event), 0U);
    }

    Status HipDriver::record(StreamHandle stream, EventHandle event)
    {
        return call("hipEventRecord", api_->event_record, object_of<void*>(event),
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
        const Status status = call(
            "hipModuleOccupancyMaxActiveBlocksPerMultiprocessor", api_->occupancy_max_active_blocks,
            &count, object_of<void*>(launch.kernel), items, std::size_t{launch.dynamic_local_size});
        if (status != Status::Ok)
        {
            return status;
        }
        return static_cast<std::uint64_t>(count) * traits_.compute_units;
    }

    Status HipDriver::launch_together(StreamHandle stream, const GpuBackend::GridLaunch& launch)
    {
        void* argument = const_cast<void*>(launch.argument);
        return call("hipModuleLaunchCooperativeKernel", api_->launch_cooperative_kernel,
                    object_of<void*>(launch.kernel), launch.counts[2], launch.counts[1],
                    launch.counts[0], launch.sizes[2], launch.sizes[1], launch.sizes[0],
                    launch.dynamic_local_size, object_of<void*>(stream), &argument);
    }

    Result<EventHandle> HipDriver::create_event(Runtime::MarkerTiming timing)
    {
        void* event = nullptr;
        const unsigned flags =
            timing == Runtime::MarkerTiming::Timed ? K_EVENT_TIMED : K_EVENT_UNTIMED;
        const Status status = call("hipEventCreateWithFlags", api_->event_create, &event, flags);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<EventHandle>(event);
    }

    void HipDriver::destroy_event(EventHandle event) noexcept
    {
        static_cast<void>(call("hipEventDestroy", api_->event_destroy, object_of<void*>(event)));
    }

    Result<bool> HipDriver::is_reached(EventHandle event)
    {
        const Status entered = enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
        const int error = api_->event_query(object_of<void*>(event));
        if (error == 0 || error == GpuBackend::K_NOT_READY)
        {
            return error == 0;
        }
        log_hip_error(*api_, "hipEventQuery", error);
        return GpuBackend::driver_status(error);
    }

    Status HipDriver::wait(EventHandle event)
    {
        return call("hipEventSynchronize", api_->event_synchronize, object_of<void*>(event));
    }

    Result<float> HipDriver::milliseconds_between(EventHandle start, EventHandle end)
    {
        float milliseconds = 0;
        const Status status = call("hipEventElapsedTime", api_->event_elapsed_time, &milliseconds,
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
                status = call("hipMalloc", api_->malloc_device, &pointer, size);
                break;
            case Runtime::MemoryKind::Shared:
                status =
                    call("hipMallocManaged", api_->malloc_managed, &pointer, size, K_ATTACH_GLOBAL);
                break;
            case Runtime::MemoryKind::Host:
                status = call("hipHostMalloc", api_->host_malloc, &pointer, size, K_HOST_PORTABLE);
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
        return kind == Runtime::MemoryKind::Host ? call("hipHostFree", api_->host_free, block)
                                                 : call("hipFree", api_->free_device, block);
    }

    bool HipDriver::has_ordered_memory() const noexcept
    {
        return traits_.has_memory_pools;
    }

    Result<void*> HipDriver::allocate_ordered(StreamHandle stream, std::size_t size)
    {
        void* pointer = nullptr;
        const Status status =
            call("hipMallocAsync", api_->malloc_async, &pointer, size, object_of<void*>(stream));
        if (status != Status::Ok)
        {
            return status;
        }
        return pointer;
    }

    Status HipDriver::release_ordered(StreamHandle stream, void* block)
    {
        return call("hipFreeAsync", api_->free_async, block, object_of<void*>(stream));
    }

    std::vector<GpuBackend::CodeBytes> HipDriver::usable_code(const DeviceImage::Image& image) const
    {
        return usable_hip_code(image, traits_.architecture);
    }

    Result<ModuleHandle> HipDriver::load_module(GpuBackend::CodeBytes code)
    {
        void* module = nullptr;
        const Status status = call("hipModuleLoadData", api_->module_load_data, &module,
                                   static_cast<const void*>(code.data()));
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<ModuleHandle>(module);
    }

    void HipDriver::unload_module(ModuleHandle module) noexcept
    {
        static_cast<void>(call("hipModuleUnload", api_->module_unload, object_of<void*>(module)));
    }

    Result<FunctionHandle> HipDriver::find_function(ModuleHandle module, std::string_view name)
    {
        void* function = nullptr;
        const std::string terminated(name);
        const Status status = call("hipModuleGetFunction", api_->module_get_function, &function,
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
        Status status =
            call("hipFuncGetAttribute", api_->func_get_attribute, &largest_group,
                 static_cast<int>(HipFunctionAttribute::GroupItems), object_of<void*>(function));
        if (status == Status::Ok)
        {
            status = call("hipFuncGetAttribute", api_->func_get_attribute, &private_bytes,
                          static_cast<int>(HipFunctionAttribute::PrivateBytes),
                          object_of<void*>(function));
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
} // namespace SushiSYCL::HipBackend

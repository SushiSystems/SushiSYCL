/**************************************************************************/
/* cuda_driver.cpp                                                        */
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
 * @file cuda_driver.cpp
 * @brief Calls the CUDA driver for one open GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/cuda_driver.hpp>

#include <array>
#include <cstdint>
#include <new>
#include <string>
#include <utility>

#include <SushiSYCL/cuda/usable_cuda_code.hpp>
#include <SushiSYCL/gpu_driver/driver_status.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "cuda_errors.hpp"
#include "cuda_log_category.hpp"

namespace SushiSYCL::CudaBackend
{
    using GpuBackend::EventHandle;
    using GpuBackend::FunctionHandle;
    using GpuBackend::handle_of;
    using GpuBackend::ModuleHandle;
    using GpuBackend::object_of;
    using GpuBackend::StreamHandle;

    namespace
    {
        /// @brief Returns @p pointer as an address of the driver.
        CudaAddress address_of(const void* pointer) noexcept
        {
            return static_cast<CudaAddress>(reinterpret_cast<std::uintptr_t>(pointer));
        }

        /// @brief Returns @p address as a pointer.
        void* pointer_of(CudaAddress address) noexcept
        {
            return reinterpret_cast<void*>(static_cast<std::uintptr_t>(address));
        }

        /// @brief Returns where @p pointer lies: memory the driver does not know is the host's.
        unsigned memory_type_of(const CudaApi& api, const void* pointer) noexcept
        {
            unsigned type = K_MEMORY_HOST;
            const int error =
                api.pointer_get_attribute(&type, K_POINTER_MEMORY_TYPE, address_of(pointer));
            return error == 0 ? type : K_MEMORY_HOST;
        }

        /// @brief Returns an attribute of @p device, or 0 when the driver refuses the question.
        std::uint64_t limit_of(const CudaApi& api, CudaAttribute attribute, int device) noexcept
        {
            int value = 0;
            const int error = api.device_get_attribute(&value, static_cast<int>(attribute), device);
            return error == 0 && value > 0 ? static_cast<std::uint64_t>(value) : 0;
        }
    } // namespace

    Result<std::unique_ptr<GpuBackend::GpuDriver>>
    CudaDriver::open(std::shared_ptr<const CudaApi> api, int device)
    {
        void* context = nullptr;
        if (const int error = api->primary_context_retain(&context, device); error != 0)
        {
            log_cuda_error(*api, "cuDevicePrimaryCtxRetain", error);
            return GpuBackend::driver_status(error);
        }
        const auto limit = [&](CudaAttribute attribute)
        {
            return limit_of(*api, attribute, device);
        };
        constexpr std::uint64_t K_NO_LIMIT = ~std::uint64_t{0};
        Traits traits;
        traits.capability = static_cast<int>(limit(CudaAttribute::ArchitectureMajor) * 10 +
                                             limit(CudaAttribute::ArchitectureMinor));
        traits.has_memory_pools = limit(CudaAttribute::HasMemoryPools) != 0;
        traits.launches_together = limit(CudaAttribute::LaunchesTogether) != 0;
        traits.compute_units = limit(CudaAttribute::ComputeUnits);
        traits.limits.counts = {limit(CudaAttribute::GroupCountZ),
                                limit(CudaAttribute::GroupCountY),
                                limit(CudaAttribute::GroupCountX)};
        traits.limits.items = {K_NO_LIMIT, K_NO_LIMIT, K_NO_LIMIT};
        std::unique_ptr<GpuBackend::GpuDriver> driver(new (std::nothrow)
                                                          CudaDriver(api, device, context, traits));
        if (driver == nullptr)
        {
            static_cast<void>(api->primary_context_release(device));
            return Status::OutOfHostMemory;
        }
        return driver;
    }

    CudaDriver::CudaDriver(std::shared_ptr<const CudaApi> api, int device, void* context,
                           const Traits& traits) noexcept
        : api_(std::move(api)), device_(device), context_(context), traits_(traits)
    {
    }

    CudaDriver::~CudaDriver()
    {
        if (const int error = api_->primary_context_release(device_); error != 0)
        {
            log_cuda_error(*api_, "cuDevicePrimaryCtxRelease", error);
        }
    }

    Status CudaDriver::enter() const
    {
        void* current = nullptr;
        if (api_->context_get_current(&current) == 0 && current == context_)
        {
            return Status::Ok;
        }
        const int error = api_->context_set_current(context_);
        if (error != 0)
        {
            log_cuda_error(*api_, "cuCtxSetCurrent", error);
        }
        return GpuBackend::driver_status(error);
    }

    template <typename Function, typename... Arguments>
    Status CudaDriver::call(const char* name, Function function, Arguments... arguments) const
    {
        const Status entered = enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
        const int error = function(arguments...);
        if (error != 0)
        {
            log_cuda_error(*api_, name, error);
        }
        return GpuBackend::driver_status(error);
    }

    Runtime::GridLimits CudaDriver::grid_limits() const noexcept
    {
        return traits_.limits;
    }

    Result<StreamHandle> CudaDriver::create_stream()
    {
        void* stream = nullptr;
        const Status status =
            call("cuStreamCreate", api_->stream_create, &stream, K_STREAM_NON_BLOCKING);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<StreamHandle>(stream);
    }

    void CudaDriver::destroy_stream(StreamHandle stream) noexcept
    {
        static_cast<void>(call("cuStreamDestroy", api_->stream_destroy, object_of<void*>(stream)));
    }

    Status CudaDriver::synchronise(StreamHandle stream)
    {
        return call("cuStreamSynchronize", api_->stream_synchronize, object_of<void*>(stream));
    }

    Status CudaDriver::launch(StreamHandle stream, const GpuBackend::GridLaunch& launch)
    {
        std::size_t size = launch.argument_size;
        std::array<void*, 5> extra{pointer_of(K_LAUNCH_BUFFER), const_cast<void*>(launch.argument),
                                   pointer_of(K_LAUNCH_SIZE), &size, pointer_of(K_LAUNCH_END)};
        return call("cuLaunchKernel", api_->launch_kernel, object_of<void*>(launch.kernel),
                    launch.counts[2], launch.counts[1], launch.counts[0], launch.sizes[2],
                    launch.sizes[1], launch.sizes[0], launch.dynamic_local_size,
                    object_of<void*>(stream), static_cast<void**>(nullptr), extra.data());
    }

    Status CudaDriver::copy(StreamHandle stream, void* destination, const void* source,
                            std::size_t size)
    {
        return call("cuMemcpyAsync", api_->memcpy_async, address_of(destination),
                    address_of(source), size, object_of<void*>(stream));
    }

    Status CudaDriver::copy_rows(StreamHandle stream, const GpuBackend::RowCopy& rows)
    {
        const Status entered = enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
        CudaRowCopy copy;
        copy.source_type = memory_type_of(*api_, rows.source);
        copy.source_host = rows.source;
        copy.source_device = address_of(rows.source);
        copy.source_pitch = rows.source_stride;
        copy.destination_type = memory_type_of(*api_, rows.destination);
        copy.destination_host = rows.destination;
        copy.destination_device = address_of(rows.destination);
        copy.destination_pitch = rows.destination_stride;
        copy.width = rows.row_size;
        copy.height = rows.row_count;
        return call("cuMemcpy2DAsync", api_->memcpy_2d_async, &copy, object_of<void*>(stream));
    }

    Status CudaDriver::set(StreamHandle stream, void* destination, Runtime::SetPattern pattern,
                           std::size_t count)
    {
        const CudaAddress address = address_of(destination);
        void* const queue = object_of<void*>(stream);
        switch (pattern.size)
        {
            case 1:
                return call("cuMemsetD8Async", api_->memset_d8_async, address,
                            static_cast<unsigned char>(pattern.bits), count, queue);
            case 2:
                return call("cuMemsetD16Async", api_->memset_d16_async, address,
                            static_cast<unsigned short>(pattern.bits), count, queue);
            default:
                return call("cuMemsetD32Async", api_->memset_d32_async, address, pattern.bits,
                            count, queue);
        }
    }

    Status CudaDriver::wait_for(StreamHandle stream, EventHandle event)
    {
        return call("cuStreamWaitEvent", api_->stream_wait_event, object_of<void*>(stream),
                    object_of<void*>(event), 0U);
    }

    Status CudaDriver::record(StreamHandle stream, EventHandle event)
    {
        return call("cuEventRecord", api_->event_record, object_of<void*>(event),
                    object_of<void*>(stream));
    }

    bool CudaDriver::has_cooperative_launch() const noexcept
    {
        return traits_.launches_together;
    }

    Result<std::uint64_t> CudaDriver::resident_groups(const GpuBackend::GridLaunch& launch)
    {
        int count = 0;
        const int items = static_cast<int>(launch.sizes[0] * launch.sizes[1] * launch.sizes[2]);
        const Status status = call(
            "cuOccupancyMaxActiveBlocksPerMultiprocessor", api_->occupancy_max_active_blocks,
            &count, object_of<void*>(launch.kernel), items, std::size_t{launch.dynamic_local_size});
        if (status != Status::Ok)
        {
            return status;
        }
        return static_cast<std::uint64_t>(count) * traits_.compute_units;
    }

    Status CudaDriver::launch_together(StreamHandle stream, const GpuBackend::GridLaunch& launch)
    {
        void* argument = const_cast<void*>(launch.argument);
        return call("cuLaunchCooperativeKernel", api_->launch_cooperative_kernel,
                    object_of<void*>(launch.kernel), launch.counts[2], launch.counts[1],
                    launch.counts[0], launch.sizes[2], launch.sizes[1], launch.sizes[0],
                    launch.dynamic_local_size, object_of<void*>(stream), &argument);
    }

    Result<EventHandle> CudaDriver::create_event(Runtime::MarkerTiming timing)
    {
        void* event = nullptr;
        const unsigned flags =
            timing == Runtime::MarkerTiming::Timed ? K_EVENT_TIMED : K_EVENT_UNTIMED;
        const Status status = call("cuEventCreate", api_->event_create, &event, flags);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<EventHandle>(event);
    }

    void CudaDriver::destroy_event(EventHandle event) noexcept
    {
        static_cast<void>(call("cuEventDestroy", api_->event_destroy, object_of<void*>(event)));
    }

    Result<bool> CudaDriver::is_reached(EventHandle event)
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
        log_cuda_error(*api_, "cuEventQuery", error);
        return GpuBackend::driver_status(error);
    }

    Status CudaDriver::wait(EventHandle event)
    {
        return call("cuEventSynchronize", api_->event_synchronize, object_of<void*>(event));
    }

    Result<float> CudaDriver::milliseconds_between(EventHandle start, EventHandle end)
    {
        float milliseconds = 0;
        const Status status = call("cuEventElapsedTime", api_->event_elapsed_time, &milliseconds,
                                   object_of<void*>(start), object_of<void*>(end));
        if (status != Status::Ok)
        {
            return status;
        }
        return milliseconds;
    }

    Result<void*> CudaDriver::allocate(Runtime::MemoryKind kind, std::size_t size)
    {
        if (kind == Runtime::MemoryKind::Host)
        {
            void* pointer = nullptr;
            const Status status =
                call("cuMemHostAlloc", api_->mem_host_alloc, &pointer, size, K_HOST_PORTABLE);
            if (status != Status::Ok)
            {
                return status == Status::OutOfDeviceMemory ? Status::OutOfHostMemory : status;
            }
            return pointer;
        }
        CudaAddress address = 0;
        const Status status = kind == Runtime::MemoryKind::Shared
                                  ? call("cuMemAllocManaged", api_->mem_alloc_managed, &address,
                                         size, K_ATTACH_GLOBAL)
                                  : call("cuMemAlloc", api_->mem_alloc, &address, size);
        if (status != Status::Ok)
        {
            return status;
        }
        return pointer_of(address);
    }

    Status CudaDriver::release(Runtime::MemoryKind kind, void* block)
    {
        return kind == Runtime::MemoryKind::Host
                   ? call("cuMemFreeHost", api_->mem_free_host, block)
                   : call("cuMemFree", api_->mem_free, address_of(block));
    }

    bool CudaDriver::has_ordered_memory() const noexcept
    {
        return traits_.has_memory_pools;
    }

    Result<void*> CudaDriver::allocate_ordered(StreamHandle stream, std::size_t size)
    {
        CudaAddress address = 0;
        const Status status = call("cuMemAllocAsync", api_->mem_alloc_async, &address, size,
                                   object_of<void*>(stream));
        if (status != Status::Ok)
        {
            return status;
        }
        return pointer_of(address);
    }

    Status CudaDriver::release_ordered(StreamHandle stream, void* block)
    {
        return call("cuMemFreeAsync", api_->mem_free_async, address_of(block),
                    object_of<void*>(stream));
    }

    std::vector<GpuBackend::CodeBytes>
    CudaDriver::usable_code(const DeviceImage::Image& image) const
    {
        return usable_cuda_code(image, traits_.capability);
    }

    Result<ModuleHandle> CudaDriver::load_module(GpuBackend::CodeBytes code)
    {
        const Status entered = enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
        std::array<char, 1024> log{};
        std::array<int, 2> options{K_JIT_ERROR_LOG, K_JIT_ERROR_LOG_SIZE};
        std::array<void*, 2> values{log.data(), pointer_of(log.size())};
        void* module = nullptr;
        const int error =
            api_->module_load_data_ex(&module, code.data(), static_cast<unsigned>(options.size()),
                                      options.data(), values.data());
        if (error != 0)
        {
            SY_LOG_WARN(K_CUDA_LOG_CATEGORY,
                        "the driver refuses {} bytes of device code: {}{}{}; the next code of the "
                        "image is tried, if it has one",
                        code.size(), cuda_error_name(*api_, error), log[0] == '\0' ? "" : ", ",
                        log.data());
            return GpuBackend::driver_status(error);
        }
        return handle_of<ModuleHandle>(module);
    }

    void CudaDriver::unload_module(ModuleHandle module) noexcept
    {
        static_cast<void>(call("cuModuleUnload", api_->module_unload, object_of<void*>(module)));
    }

    Result<FunctionHandle> CudaDriver::find_function(ModuleHandle module, std::string_view name)
    {
        void* function = nullptr;
        const std::string terminated(name);
        const Status status = call("cuModuleGetFunction", api_->module_get_function, &function,
                                   object_of<void*>(module), terminated.c_str());
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<FunctionHandle>(function);
    }

    std::optional<std::size_t> CudaDriver::argument_size(FunctionHandle function)
    {
        std::size_t offset = 0;
        std::size_t size = 0;
        if (api_->func_get_param_info == nullptr ||
            call("cuFuncGetParamInfo", api_->func_get_param_info, object_of<void*>(function),
                 std::size_t{0}, &offset, &size) != Status::Ok)
        {
            return std::nullopt;
        }
        return size;
    }

    Result<Runtime::KernelFacts> CudaDriver::describe(FunctionHandle function)
    {
        int largest_group = 0;
        int private_bytes = 0;
        Status status =
            call("cuFuncGetAttribute", api_->func_get_attribute, &largest_group,
                 static_cast<int>(CudaFunctionAttribute::GroupItems), object_of<void*>(function));
        if (status == Status::Ok)
        {
            status = call("cuFuncGetAttribute", api_->func_get_attribute, &private_bytes,
                          static_cast<int>(CudaFunctionAttribute::PrivateBytes),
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
} // namespace SushiSYCL::CudaBackend

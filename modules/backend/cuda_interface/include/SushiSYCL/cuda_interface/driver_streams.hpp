/**************************************************************************/
/* driver_streams.hpp                                                     */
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
 * @file driver_streams.hpp
 * @brief Declares DriverStreams, the calls to streams that the vendors share.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_address.hpp>
#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/cuda_interface/launch_argument.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/stream_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Makes streams and gives them launches, sets and events; the vendor adds its copies.
    template <Vendor Type>
    class DriverStreams : public GpuBackend::StreamCalls
    {
        public:
            [[nodiscard]] Runtime::GridLimits grid_limits() const noexcept final
            {
                return limits_;
            }

            [[nodiscard]] Result<GpuBackend::StreamHandle> create_stream() final
            {
                void* stream = nullptr;
                const Status status =
                    device_->call(device_->api().stream_create, &stream, K_STREAM_NON_BLOCKING);
                if (status != Status::Ok)
                {
                    return status;
                }
                return GpuBackend::handle_of<GpuBackend::StreamHandle>(stream);
            }

            void destroy_stream(GpuBackend::StreamHandle stream) noexcept final
            {
                static_cast<void>(
                    device_->call(device_->api().stream_destroy, object_of(stream)));
            }

            Status synchronise(GpuBackend::StreamHandle stream) final
            {
                return device_->call(device_->api().stream_synchronize, object_of(stream));
            }

            Status launch(GpuBackend::StreamHandle stream,
                          const GpuBackend::GridLaunch& launch) final
            {
                LaunchArgument argument(launch, Type::K_LAUNCH_END);
                return device_->call(device_->api().launch_kernel, object_of(launch.kernel),
                                     launch.counts[2], launch.counts[1], launch.counts[0],
                                     launch.sizes[2], launch.sizes[1], launch.sizes[0],
                                     launch.dynamic_local_size, object_of(stream), nullptr,
                                     argument.extra());
            }

            Status set(GpuBackend::StreamHandle stream, void* destination,
                       Runtime::SetPattern pattern, std::size_t count) final
            {
                using Api = typename Type::Api;
                const Api& api = device_->api();
                const auto address = address_of<typename Api::Address>(destination);
                switch (pattern.size)
                {
                    case 1:
                        return device_->call(api.memset_d8_async, address,
                                             static_cast<unsigned char>(pattern.bits), count,
                                             object_of(stream));
                    case 2:
                        return device_->call(api.memset_d16_async, address,
                                             static_cast<unsigned short>(pattern.bits), count,
                                             object_of(stream));
                    default:
                        return device_->call(api.memset_d32_async, address,
                                             static_cast<typename Api::Word>(pattern.bits), count,
                                             object_of(stream));
                }
            }

            Status wait_for(GpuBackend::StreamHandle stream, GpuBackend::EventHandle event) final
            {
                return device_->call(device_->api().stream_wait_event, object_of(stream),
                                     object_of(event), 0U);
            }

            Status record(GpuBackend::StreamHandle stream, GpuBackend::EventHandle event) final
            {
                return device_->call(device_->api().event_record, object_of(event),
                                     object_of(stream));
            }

        protected:
            /// @brief Calls the driver through @p device, whose launches keep to @p limits.
            DriverStreams(std::shared_ptr<const OpenDevice<Type>> device,
                          const Runtime::GridLimits& limits) noexcept
                : device_(std::move(device)), limits_(limits)
            {
            }

            /// @brief Returns the device.
            [[nodiscard]] const OpenDevice<Type>& device() const noexcept
            {
                return *device_;
            }

            /// @brief Returns the driver's own pointer to what @p handle names.
            template <typename Handle>
            [[nodiscard]] static void* object_of(Handle handle) noexcept
            {
                return GpuBackend::object_of<void*>(handle);
            }

        private:
            std::shared_ptr<const OpenDevice<Type>> device_;
            Runtime::GridLimits limits_;
    };
} // namespace SushiSYCL::CudaInterface

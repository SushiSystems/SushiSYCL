/**************************************************************************/
/* driver_events.hpp                                                      */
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
 * @file driver_events.hpp
 * @brief Declares DriverEvents, the events of the drivers of CUDA and HIP.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/event_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Makes events and waits for them.
    template <Vendor Type>
    class DriverEvents final : public GpuBackend::EventCalls
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit DriverEvents(std::shared_ptr<const OpenDevice<Type>> device) noexcept
                : device_(std::move(device))
            {
            }

            [[nodiscard]] Result<GpuBackend::EventHandle>
            create_event(Runtime::MarkerTiming timing) override
            {
                void* event = nullptr;
                const unsigned flags =
                    timing == Runtime::MarkerTiming::Timed ? K_EVENT_TIMED : K_EVENT_UNTIMED;
                const Status status = device_->call(device_->api().event_create, &event, flags);
                if (status != Status::Ok)
                {
                    return status;
                }
                return GpuBackend::handle_of<GpuBackend::EventHandle>(event);
            }

            void destroy_event(GpuBackend::EventHandle event) noexcept override
            {
                static_cast<void>(device_->call(device_->api().event_destroy,
                                                GpuBackend::object_of<void*>(event)));
            }

            [[nodiscard]] Result<bool> is_reached(GpuBackend::EventHandle event) override
            {
                const Status entered = device_->enter();
                if (entered != Status::Ok)
                {
                    return entered;
                }
                const typename Type::Api& api = device_->api();
                const int error = api.event_query(GpuBackend::object_of<void*>(event));
                if (error == 0 || error == K_NOT_READY)
                {
                    return error == 0;
                }
                return checked<Type>(api, api.event_query.name(), error);
            }

            Status wait(GpuBackend::EventHandle event) override
            {
                return device_->call(device_->api().event_synchronize,
                                     GpuBackend::object_of<void*>(event));
            }

            [[nodiscard]] Result<float> milliseconds_between(GpuBackend::EventHandle start,
                                                             GpuBackend::EventHandle end) override
            {
                float milliseconds = 0;
                const Status status = device_->call(
                    device_->api().event_elapsed_time, &milliseconds,
                    GpuBackend::object_of<void*>(start), GpuBackend::object_of<void*>(end));
                if (status != Status::Ok)
                {
                    return status;
                }
                return milliseconds;
            }

        private:
            std::shared_ptr<const OpenDevice<Type>> device_;
    };
} // namespace SushiSYCL::CudaInterface

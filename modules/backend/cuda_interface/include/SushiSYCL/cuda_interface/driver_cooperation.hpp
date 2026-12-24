/**************************************************************************/
/* driver_cooperation.hpp                                                 */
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
 * @file driver_cooperation.hpp
 * @brief Declares DriverCooperation, launches whose groups all run at once.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/cooperative_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Launches groups that wait for each other on a device that can.
    template <Vendor Type>
    class DriverCooperation final : public GpuBackend::CooperativeCalls
    {
        public:
            /// @brief Calls the driver through @p device, which has @p compute_units processors.
            DriverCooperation(std::shared_ptr<const OpenDevice<Type>> device,
                              std::uint64_t compute_units) noexcept
                : device_(std::move(device)), compute_units_(compute_units)
            {
            }

            [[nodiscard]] Result<std::uint64_t>
            resident_groups(const GpuBackend::GridLaunch& launch) override
            {
                int count = 0;
                const auto items =
                    static_cast<int>(launch.sizes[0] * launch.sizes[1] * launch.sizes[2]);
                const Status status = device_->call(device_->api().occupancy_max_active_blocks,
                                                    &count,
                                                    GpuBackend::object_of<void*>(launch.kernel),
                                                    items, std::size_t{launch.dynamic_local_size});
                if (status != Status::Ok)
                {
                    return status;
                }
                return static_cast<std::uint64_t>(count) * compute_units_;
            }

            Status launch_together(GpuBackend::StreamHandle stream,
                                   const GpuBackend::GridLaunch& launch) override
            {
                void* argument = const_cast<void*>(launch.argument);
                return device_->call(device_->api().launch_cooperative_kernel,
                                     GpuBackend::object_of<void*>(launch.kernel), launch.counts[2],
                                     launch.counts[1], launch.counts[0], launch.sizes[2],
                                     launch.sizes[1], launch.sizes[0], launch.dynamic_local_size,
                                     GpuBackend::object_of<void*>(stream), &argument);
            }

        private:
            std::shared_ptr<const OpenDevice<Type>> device_;
            std::uint64_t compute_units_;
    };
} // namespace SushiSYCL::CudaInterface

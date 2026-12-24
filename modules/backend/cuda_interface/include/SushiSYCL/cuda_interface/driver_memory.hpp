/**************************************************************************/
/* driver_memory.hpp                                                      */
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
 * @file driver_memory.hpp
 * @brief Declares DriverMemory, the allocations of the drivers of CUDA and HIP.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_address.hpp>
#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/memory_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Allocates and frees the three kinds of memory.
    template <Vendor Type>
    class DriverMemory final : public GpuBackend::MemoryCalls
    {
            using Address = typename Type::Api::Address;

        public:
            /// @brief Calls the driver through @p device.
            explicit DriverMemory(std::shared_ptr<const OpenDevice<Type>> device) noexcept
                : device_(std::move(device))
            {
            }

            [[nodiscard]] Result<void*> allocate(Runtime::MemoryKind kind,
                                                 std::size_t size) override
            {
                if (kind == Runtime::MemoryKind::Host)
                {
                    return allocate_on_host(size);
                }
                Address address{};
                const Status status =
                    kind == Runtime::MemoryKind::Shared
                        ? device_->call(device_->api().mem_alloc_managed, &address, size,
                                        K_ATTACH_GLOBAL)
                        : device_->call(device_->api().mem_alloc, &address, size);
                if (status != Status::Ok)
                {
                    return status;
                }
                return pointer_of(address);
            }

            Status release(Runtime::MemoryKind kind, void* block) override
            {
                return kind == Runtime::MemoryKind::Host
                           ? device_->call(device_->api().mem_free_host, block)
                           : device_->call(device_->api().mem_free, address_of<Address>(block));
            }

        private:
            /// @brief Allocates @p size bytes of the host, which every device reaches.
            [[nodiscard]] Result<void*> allocate_on_host(std::size_t size)
            {
                void* pointer = nullptr;
                const Status status =
                    device_->call(device_->api().mem_host_alloc, &pointer, size, K_HOST_PORTABLE);
                if (status != Status::Ok)
                {
                    // The driver has one number for both memories.
                    return status == Status::OutOfDeviceMemory ? Status::OutOfHostMemory : status;
                }
                return pointer;
            }

            std::shared_ptr<const OpenDevice<Type>> device_;
    };
} // namespace SushiSYCL::CudaInterface

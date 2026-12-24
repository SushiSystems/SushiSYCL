/**************************************************************************/
/* driver_ordered_memory.hpp                                              */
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
 * @file driver_ordered_memory.hpp
 * @brief Declares DriverOrderedMemory, allocations made as commands of a stream.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_address.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/ordered_memory_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Allocates from the memory pool of a device, which has one.
    template <Vendor Type>
    class DriverOrderedMemory final : public GpuBackend::OrderedMemoryCalls
    {
            using Address = typename Type::Api::Address;

        public:
            /// @brief Calls the driver through @p device.
            explicit DriverOrderedMemory(std::shared_ptr<const OpenDevice<Type>> device) noexcept
                : device_(std::move(device))
            {
            }

            [[nodiscard]] Result<void*> allocate(GpuBackend::StreamHandle stream,
                                                 std::size_t size) override
            {
                Address address{};
                const Status status = device_->call(device_->api().mem_alloc_async, &address, size,
                                                    GpuBackend::object_of<void*>(stream));
                if (status != Status::Ok)
                {
                    return status;
                }
                return pointer_of(address);
            }

            Status release(GpuBackend::StreamHandle stream, void* block) override
            {
                return device_->call(device_->api().mem_free_async, address_of<Address>(block),
                                     GpuBackend::object_of<void*>(stream));
            }

        private:
            std::shared_ptr<const OpenDevice<Type>> device_;
    };
} // namespace SushiSYCL::CudaInterface

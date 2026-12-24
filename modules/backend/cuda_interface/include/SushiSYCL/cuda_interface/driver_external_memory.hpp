/**************************************************************************/
/* driver_external_memory.hpp                                             */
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
 * @file driver_external_memory.hpp
 * @brief Declares DriverExternalMemory, the import of memory of Vulkan.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_address.hpp>
#include <SushiSYCL/cuda_interface/external_descriptions.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/external_resources/external_memory.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Imports memory of Vulkan and maps it.
    template <Vendor Type>
    class DriverExternalMemory final : public Runtime::ExternalMemoryCapability
    {
            using Address = typename Type::Api::Address;

        public:
            /// @brief Calls the driver through @p device.
            explicit DriverExternalMemory(std::shared_ptr<const OpenDevice<Type>> device) noexcept
                : device_(std::move(device))
            {
            }

            [[nodiscard]] Result<Runtime::ImportedMemory>
            import_memory(const Runtime::ExternalMemoryRequest& request) override
            {
                const Result<MemoryHandleDescription> description = describe_memory(request);
                if (!description)
                {
                    return description.status();
                }
                void* memory = nullptr;
                const Status status = device_->call(device_->api().import_external_memory, &memory,
                                                    &description.value());
                if (status != Status::Ok)
                {
                    return status;
                }
                return GpuBackend::handle_of<Runtime::ImportedMemory>(memory);
            }

            [[nodiscard]] Result<void*> map(Runtime::ImportedMemory memory,
                                            const Runtime::MemoryPart& part) override
            {
                MemoryPartDescription description;
                description.offset = part.offset;
                description.size = part.size;
                Address address{};
                const Status status = device_->call(
                    device_->api().external_memory_get_mapped_buffer, &address,
                    GpuBackend::object_of<void*>(memory), &description);
                if (status != Status::Ok)
                {
                    return status;
                }
                return pointer_of(address);
            }

            Status unmap(void* address) override
            {
                return device_->call(device_->api().mem_free, address_of<Address>(address));
            }

            Status release(Runtime::ImportedMemory memory) override
            {
                return device_->call(device_->api().destroy_external_memory,
                                     GpuBackend::object_of<void*>(memory));
            }

        private:
            std::shared_ptr<const OpenDevice<Type>> device_;
    };
} // namespace SushiSYCL::CudaInterface

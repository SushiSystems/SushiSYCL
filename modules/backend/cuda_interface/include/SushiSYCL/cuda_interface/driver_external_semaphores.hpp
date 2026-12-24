/**************************************************************************/
/* driver_external_semaphores.hpp                                         */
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
 * @file driver_external_semaphores.hpp
 * @brief Declares DriverExternalSemaphores, Vulkan's semaphores in streams.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/cuda_interface/external_descriptions.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/external_semaphore_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Imports semaphores of Vulkan and gives streams their waits and signals.
    template <Vendor Type>
    class DriverExternalSemaphores final : public GpuBackend::ExternalSemaphoreCalls
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit DriverExternalSemaphores(
                std::shared_ptr<const OpenDevice<Type>> device) noexcept
                : device_(std::move(device))
            {
            }

            [[nodiscard]] Result<Runtime::ImportedSemaphore>
            import_semaphore(const Runtime::ExternalSemaphoreRequest& request) override
            {
                const Result<SemaphoreHandleDescription> description = describe_semaphore(request);
                if (!description)
                {
                    return description.status();
                }
                void* semaphore = nullptr;
                const Status status = device_->call(device_->api().import_external_semaphore,
                                                    &semaphore, &description.value());
                if (status != Status::Ok)
                {
                    return status;
                }
                return GpuBackend::handle_of<Runtime::ImportedSemaphore>(semaphore);
            }

            Status release(Runtime::ImportedSemaphore semaphore) override
            {
                return device_->call(device_->api().destroy_external_semaphore,
                                     GpuBackend::object_of<void*>(semaphore));
            }

            Status wait(GpuBackend::StreamHandle stream, Runtime::ImportedSemaphore semaphore,
                        std::uint64_t value) override
            {
                return use(device_->api().wait_external_semaphores, stream, semaphore, value);
            }

            Status signal(GpuBackend::StreamHandle stream, Runtime::ImportedSemaphore semaphore,
                          std::uint64_t value) override
            {
                return use(device_->api().signal_external_semaphores, stream, semaphore, value);
            }

        private:
            /// @brief Gives @p stream the use of @p semaphore that @p function makes.
            template <typename Signature>
            Status use(const NamedFunction<Signature>& function, GpuBackend::StreamHandle stream,
                       Runtime::ImportedSemaphore semaphore, std::uint64_t value)
            {
                SemaphoreUse wanted;
                wanted.value = value;
                void* const object = GpuBackend::object_of<void*>(semaphore);
                return device_->call(function, &object, &wanted, 1U,
                                     GpuBackend::object_of<void*>(stream));
            }

            std::shared_ptr<const OpenDevice<Type>> device_;
    };
} // namespace SushiSYCL::CudaInterface

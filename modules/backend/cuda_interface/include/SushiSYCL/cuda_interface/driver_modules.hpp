/**************************************************************************/
/* driver_modules.hpp                                                     */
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
 * @file driver_modules.hpp
 * @brief Declares DriverModules, the calls to modules that the vendors share.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/module_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Finds and describes the kernels of a module; the vendor knows its code and loads it.
    template <Vendor Type>
    class DriverModules : public GpuBackend::ModuleCalls
    {
        public:
            void unload_module(GpuBackend::ModuleHandle module) noexcept final
            {
                static_cast<void>(device_->call(device_->api().module_unload,
                                                GpuBackend::object_of<void*>(module)));
            }

            [[nodiscard]] Result<GpuBackend::FunctionHandle>
            find_function(GpuBackend::ModuleHandle module, std::string_view name) override
            {
                void* function = nullptr;
                const std::string terminated(name);
                const Status status =
                    device_->call(device_->api().module_get_function, &function,
                                  GpuBackend::object_of<void*>(module), terminated.c_str());
                if (status != Status::Ok)
                {
                    return status;
                }
                return GpuBackend::handle_of<GpuBackend::FunctionHandle>(function);
            }

            [[nodiscard]] Result<Runtime::KernelFacts>
            describe(GpuBackend::FunctionHandle function) final
            {
                const Result<std::uint64_t> largest_group =
                    ask(function, FunctionAttribute::GroupItems);
                if (!largest_group)
                {
                    return largest_group.status();
                }
                const Result<std::uint64_t> private_bytes =
                    ask(function, FunctionAttribute::PrivateBytes);
                if (!private_bytes)
                {
                    return private_bytes.status();
                }
                Runtime::KernelFacts facts;
                facts.largest_group = largest_group.value();
                facts.private_bytes = private_bytes.value();
                return facts;
            }

        protected:
            /// @brief Calls the driver through @p device.
            explicit DriverModules(std::shared_ptr<const OpenDevice<Type>> device) noexcept
                : device_(std::move(device))
            {
            }

            /// @brief Returns the device.
            [[nodiscard]] const OpenDevice<Type>& device() const noexcept
            {
                return *device_;
            }

            /// @brief Returns the property @p attribute of the kernel @p function.
            [[nodiscard]] Result<std::uint64_t> ask(GpuBackend::FunctionHandle function,
                                                    FunctionAttribute attribute)
            {
                int value = 0;
                const Status status = device_->call(device_->api().func_get_attribute, &value,
                                                    static_cast<int>(attribute),
                                                    GpuBackend::object_of<void*>(function));
                if (status != Status::Ok)
                {
                    return status;
                }
                return static_cast<std::uint64_t>(value);
            }

        private:
            std::shared_ptr<const OpenDevice<Type>> device_;
    };
} // namespace SushiSYCL::CudaInterface

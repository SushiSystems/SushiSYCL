/**************************************************************************/
/* module_calls.hpp                                                       */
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
 * @file module_calls.hpp
 * @brief Declares the calls of a GPU's driver that load code.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/kernel_slots/kernel_facts.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Holds one block of device code; a zero byte follows it.
    using CodeBytes = std::span<const std::byte>;

    /// @brief Loads the code of images on one device; any thread may call it.
    class ModuleCalls
    {
        public:
            virtual ~ModuleCalls() = default;

            /// @brief Returns the code of @p image that may run on the device, the best first.
            [[nodiscard]] virtual std::vector<CodeBytes>
            usable_code(const DeviceImage::Image& image) const = 0;

            /// @brief Loads @p code.
            /// @return `Status::Unsupported` when the device does not run it.
            [[nodiscard]] virtual Result<ModuleHandle> load_module(CodeBytes code) = 0;

            /// @brief Unloads @p module.
            virtual void unload_module(ModuleHandle module) noexcept = 0;

            /// @brief Returns the kernel @p name of @p module.
            /// @return `Status::Unsupported` when the module holds no such kernel.
            [[nodiscard]] virtual Result<FunctionHandle> find_function(ModuleHandle module,
                                                                       std::string_view name) = 0;

            /// @brief Returns how many bytes @p function takes as its argument, or nothing when the
            /// driver does not tell.
            [[nodiscard]] virtual std::optional<std::size_t>
            argument_size(FunctionHandle function) = 0;

            /// @brief Returns how @p function runs on the device.
            [[nodiscard]] virtual Result<Runtime::KernelFacts>
            describe(FunctionHandle function) = 0;
    };
} // namespace SushiSYCL::GpuBackend

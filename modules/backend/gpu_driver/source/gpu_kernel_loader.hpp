/**************************************************************************/
/* gpu_kernel_loader.hpp                                                  */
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
 * @file gpu_kernel_loader.hpp
 * @brief Declares what loads the code of images on a GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

#include <SushiSYCL/backend_interface/module_cache.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/module_calls.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Holds a kernel that is ready to launch; its address is the kernel's handle.
    struct LoadedKernel
    {
            FunctionHandle function{};                /**< Names the kernel to the driver. */
            std::optional<std::size_t> argument_size; /**< Counts the bytes it takes, when
                                               the driver tells. */
    };

    /// @brief Loads one module per image, at the first question for one of its kernels.
    class GpuKernelLoader final : public Runtime::ModuleCache
    {
        public:
            /// @brief Loads through @p calls.
            explicit GpuKernelLoader(ModuleCalls& calls) noexcept;
            GpuKernelLoader(const GpuKernelLoader&) = delete;
            GpuKernelLoader& operator=(const GpuKernelLoader&) = delete;
            GpuKernelLoader(GpuKernelLoader&&) = delete;
            GpuKernelLoader& operator=(GpuKernelLoader&&) = delete;
            ~GpuKernelLoader() override;

            [[nodiscard]] Result<Runtime::KernelHandle> find_kernel(const DeviceImage::Image& image,
                                                                    std::string_view name) override;
            [[nodiscard]] Result<Runtime::KernelFacts>
            describe(Runtime::KernelHandle kernel) override;
            void release(const DeviceImage::Image& image) noexcept override;

        private:
            /// @brief Holds the module of an image and the kernels asked for so far.
            struct LoadedModule
            {
                    ModuleHandle module{}; /**< Names the module. */
                    std::map<std::string, LoadedKernel, std::less<>>
                        kernels; /**< Holds its kernels by name, each at a fixed address. */
            };

            /// @brief Returns the module of @p image, loading it at the first call.
            [[nodiscard]] Result<LoadedModule*> module_of(const DeviceImage::Image& image);

            /// @brief Loads the first code of @p image the device accepts.
            [[nodiscard]] Result<ModuleHandle> load_first(const DeviceImage::Image& image);

            ModuleCalls& calls_;
            std::mutex mutex_;
            std::map<const DeviceImage::Image*, LoadedModule> modules_;
    };
} // namespace SushiSYCL::GpuBackend

/**************************************************************************/
/* gpu_kernel_loader.cpp                                                  */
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
 * @file gpu_kernel_loader.cpp
 * @brief Loads the code of images and finds their kernels.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_kernel_loader.hpp"

#include <new>
#include <vector>

#include <SushiSYCL/logging/log.hpp>

#include "gpu_driver_log_category.hpp"

namespace SushiSYCL::GpuBackend
{
    GpuKernelLoader::GpuKernelLoader(ModuleCalls& calls) noexcept : calls_(calls)
    {
    }

    GpuKernelLoader::~GpuKernelLoader()
    {
        for (const auto& [image, loaded] : modules_)
        {
            calls_.unload_module(loaded.module);
        }
    }

    Result<Runtime::KernelHandle> GpuKernelLoader::find_kernel(const DeviceImage::Image& image,
                                                               std::string_view name)
    {
        const std::lock_guard lock(mutex_);
        try
        {
            const Result<LoadedModule*> loaded = module_of(image);
            if (!loaded)
            {
                return loaded.status();
            }
            auto& kernels = loaded.value()->kernels;
            const auto known = kernels.find(name);
            if (known != kernels.end())
            {
                return static_cast<Runtime::KernelHandle>(&known->second);
            }
            const Result<FunctionHandle> function =
                calls_.find_function(loaded.value()->module, name);
            if (!function)
            {
                return function.status();
            }
            const LoadedKernel kernel{function.value(), calls_.argument_size(function.value())};
            return static_cast<Runtime::KernelHandle>(
                &kernels.try_emplace(std::string(name), kernel).first->second);
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_ERROR(K_GPU_DRIVER_LOG_CATEGORY,
                         "no host memory to load a device image; its kernels cannot run");
            return Status::OutOfHostMemory;
        }
    }

    Result<Runtime::KernelFacts> GpuKernelLoader::describe(Runtime::KernelHandle kernel)
    {
        return calls_.describe(static_cast<const LoadedKernel*>(kernel)->function);
    }

    void GpuKernelLoader::release(const DeviceImage::Image& image) noexcept
    {
        const std::lock_guard lock(mutex_);
        const auto found = modules_.find(&image);
        if (found != modules_.end())
        {
            calls_.unload_module(found->second.module);
            modules_.erase(found);
        }
    }

    Result<GpuKernelLoader::LoadedModule*>
    GpuKernelLoader::module_of(const DeviceImage::Image& image)
    {
        // The place is made first, so that no module is loaded and then forgotten.
        const auto [place, is_new] = modules_.try_emplace(&image);
        if (is_new)
        {
            const Result<ModuleHandle> module = load_first(image);
            if (!module)
            {
                modules_.erase(place);
                return module.status();
            }
            place->second.module = module.value();
        }
        return &place->second;
    }

    Result<ModuleHandle> GpuKernelLoader::load_first(const DeviceImage::Image& image)
    {
        try
        {
            for (const CodeBytes code : calls_.usable_code(image))
            {
                const Result<ModuleHandle> module = calls_.load_module(code);
                if (module.status() != Status::Unsupported)
                {
                    return module;
                }
            }
            return Status::Unsupported;
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }
} // namespace SushiSYCL::GpuBackend

/**************************************************************************/
/* level_zero_modules.cpp                                                 */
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
 * @file level_zero_modules.cpp
 * @brief Loads the SPIR-V of images and finds and describes its kernels.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_modules.hpp"

#include <utility>

#include <SushiSYCL/level_zero/usable_spirv.hpp>

#include "level_zero_kernel.hpp"
#include "level_zero_module.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    using GpuBackend::FunctionHandle;
    using GpuBackend::handle_of;
    using GpuBackend::ModuleHandle;
    using GpuBackend::object_of;

    LevelZeroModules::LevelZeroModules(std::shared_ptr<LevelZeroContext> context,
                                       void* device) noexcept
        : context_(std::move(context)), device_(device)
    {
    }

    std::vector<GpuBackend::CodeBytes>
    LevelZeroModules::usable_code(const DeviceImage::Image& image) const
    {
        return usable_spirv(image);
    }

    Result<ModuleHandle> LevelZeroModules::load_module(GpuBackend::CodeBytes code)
    {
        Result<std::unique_ptr<LevelZeroModule>> module =
            LevelZeroModule::create(context_->api(), context_->handle(), device_, code);
        if (!module)
        {
            return module.status();
        }
        return handle_of<ModuleHandle>(module.value().release());
    }

    void LevelZeroModules::unload_module(ModuleHandle module) noexcept
    {
        delete object_of<LevelZeroModule*>(module);
    }

    Result<FunctionHandle> LevelZeroModules::find_function(ModuleHandle module,
                                                           std::string_view name)
    {
        const Result<LevelZeroKernel*> kernel =
            object_of<LevelZeroModule*>(module)->find_kernel(name);
        if (!kernel)
        {
            return kernel.status();
        }
        return handle_of<FunctionHandle>(kernel.value());
    }

    std::optional<std::size_t> LevelZeroModules::argument_size(FunctionHandle /*function*/)
    {
        return std::nullopt;
    }

    Result<Runtime::KernelFacts> LevelZeroModules::describe(FunctionHandle function)
    {
        return object_of<LevelZeroKernel*>(function)->describe();
    }
} // namespace SushiSYCL::LevelZeroBackend

/**************************************************************************/
/* level_zero_module.cpp                                                  */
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
 * @file level_zero_module.cpp
 * @brief Compiles SPIR-V modules and finds their kernels.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_module.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>

#include <SushiLog/text/value_text.hpp>
#include <SushiSYCL/level_zero/level_zero_status.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "level_zero_errors.hpp"
#include "level_zero_log_category.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    namespace
    {
        /// @brief Returns the first characters of the build log @p log on one line.
        std::string text_of(const LevelZeroApi& api, void* log)
        {
            constexpr std::size_t K_MOST_CHARACTERS = 1000;
            std::size_t size = 0;
            if (log == nullptr || api.log_get_string(log, &size, nullptr) != 0 || size == 0)
            {
                return "no description";
            }
            std::string text(size, '\0');
            if (api.log_get_string(log, &size, text.data()) != 0)
            {
                return "no description";
            }
            text.resize(std::min(text.find('\0'), std::min(text.size(), K_MOST_CHARACTERS)));
            std::ranges::replace(text, '\n', ' ');
            return text;
        }
    } // namespace

    Result<std::unique_ptr<LevelZeroModule>> LevelZeroModule::create(const LevelZeroApi& api,
                                                                     void* context, void* device,
                                                                     GpuBackend::CodeBytes code)
    {
        ModuleDescription description;
        description.size = code.size();
        description.code = reinterpret_cast<const std::uint8_t*>(code.data());
        std::unique_ptr<LevelZeroModule> module(new LevelZeroModule(api, nullptr));
        void* log = nullptr;
        const int error = api.module_create(context, device, &description, &module->module_, &log);
        if (error != 0)
        {
            SY_LOG_WARN(K_LEVEL_ZERO_LOG_CATEGORY,
                        "the driver refuses {} bytes of SPIR-V with 0x{}: {}; the next code of the "
                        "image is tried, if it has one",
                        code.size(), SushiLog::hex(static_cast<std::uint32_t>(error), 8),
                        text_of(api, log));
        }
        if (log != nullptr)
        {
            static_cast<void>(checked("zeModuleBuildLogDestroy", api.log_destroy(log)));
        }
        if (error != 0)
        {
            return level_zero_status(error);
        }
        return module;
    }

    LevelZeroModule::LevelZeroModule(const LevelZeroApi& api, void* module) noexcept
        : api_(api), module_(module)
    {
    }

    LevelZeroModule::~LevelZeroModule()
    {
        kernels_.clear();
        if (module_ != nullptr)
        {
            static_cast<void>(checked("zeModuleDestroy", api_.module_destroy(module_)));
        }
    }

    Result<LevelZeroKernel*> LevelZeroModule::find_kernel(std::string_view name)
    {
        Result<std::unique_ptr<LevelZeroKernel>> kernel =
            LevelZeroKernel::create(api_, module_, name);
        if (!kernel)
        {
            return kernel.status();
        }
        kernels_.push_back(std::move(kernel.value()));
        return kernels_.back().get();
    }
} // namespace SushiSYCL::LevelZeroBackend

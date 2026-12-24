/**************************************************************************/
/* level_zero_modules.hpp                                                 */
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
 * @file level_zero_modules.hpp
 * @brief Declares the calls that load code and find its kernels.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include <SushiSYCL/gpu_driver/module_calls.hpp>

#include "level_zero_context.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Loads the SPIR-V of images and finds and describes its kernels.
    class LevelZeroModules final : public GpuBackend::ModuleCalls
    {
        public:
            /// @brief Loads for @p device in @p context.
            LevelZeroModules(std::shared_ptr<LevelZeroContext> context, void* device) noexcept;

            [[nodiscard]] std::vector<GpuBackend::CodeBytes>
            usable_code(const DeviceImage::Image& image) const override;
            [[nodiscard]] Result<GpuBackend::ModuleHandle>
            load_module(GpuBackend::CodeBytes code) override;
            void unload_module(GpuBackend::ModuleHandle module) noexcept override;
            [[nodiscard]] Result<GpuBackend::FunctionHandle>
            find_function(GpuBackend::ModuleHandle module, std::string_view name) override;
            [[nodiscard]] std::optional<std::size_t>
            argument_size(GpuBackend::FunctionHandle function) override;
            [[nodiscard]] Result<Runtime::KernelFacts>
            describe(GpuBackend::FunctionHandle function) override;

        private:
            std::shared_ptr<LevelZeroContext> context_;
            void* device_;
    };
} // namespace SushiSYCL::LevelZeroBackend

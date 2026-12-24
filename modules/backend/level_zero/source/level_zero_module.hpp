/**************************************************************************/
/* level_zero_module.hpp                                                  */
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
 * @file level_zero_module.hpp
 * @brief Declares a loaded SPIR-V module and the kernels asked of it.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <memory>
#include <string_view>
#include <vector>

#include <SushiSYCL/gpu_driver/module_calls.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>
#include <SushiSYCL/status/result.hpp>

#include "level_zero_kernel.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Owns a module and the kernels asked of it; one thread at a time calls it.
    class LevelZeroModule final
    {
        public:
            /// @brief Compiles @p code for @p device in @p context, and logs why it does not.
            [[nodiscard]] static Result<std::unique_ptr<LevelZeroModule>>
            create(const LevelZeroApi& api, void* context, void* device,
                   GpuBackend::CodeBytes code);

            LevelZeroModule(const LevelZeroModule&) = delete;
            LevelZeroModule& operator=(const LevelZeroModule&) = delete;
            LevelZeroModule(LevelZeroModule&&) = delete;
            LevelZeroModule& operator=(LevelZeroModule&&) = delete;
            ~LevelZeroModule();

            /// @brief Returns the kernel @p name, which lives as long as the module.
            [[nodiscard]] Result<LevelZeroKernel*> find_kernel(std::string_view name);

        private:
            /// @brief Takes over @p module.
            LevelZeroModule(const LevelZeroApi& api, void* module) noexcept;

            const LevelZeroApi& api_;
            void* module_;
            std::vector<std::unique_ptr<LevelZeroKernel>> kernels_;
    };
} // namespace SushiSYCL::LevelZeroBackend

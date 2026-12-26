/**************************************************************************/
/* spirv_target.hpp                                                       */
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
 * @file spirv_target.hpp
 * @brief Declares the target of GPUs that take SPIR-V.
 * @author Mustafa Garip
 * @see modules/compiler/spirv_target/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/spirv_target/spirv_compiler.hpp>
#include <SushiSYCL/driver/device_target.hpp>

namespace SushiSYCL::Compiler
{
    /// @brief Claims the name `spir64` and hands their sources to its compiler.
    class SpirvTarget final : public DeviceTarget
    {
        public:
            [[nodiscard]] std::string_view spelling() const noexcept override;
            [[nodiscard]] bool claims(std::string_view name) const noexcept override;

            /// @brief Returns `spir64`, which the driver of every Intel GPU compiles.
            [[nodiscard]] std::vector<std::string> portable_names() const override;

            /// @brief Returns `spir64` when the Level Zero backend finds one of @p devices.
            [[nodiscard]] std::vector<std::string>
            names_on(const std::vector<MachineDevice>& devices) const override;

            /// @brief Returns no macro: a launch on the GPU needs only the name of its kernel.
            [[nodiscard]] std::vector<std::string> host_pass_macros() const override;
            [[nodiscard]] const DeviceCompiler* device_compiler() const noexcept override;

        private:
            SpirvCompiler compiler_; /**< Compiles the kernels. */
    };
} // namespace SushiSYCL::Compiler

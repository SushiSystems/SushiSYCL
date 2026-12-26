/**************************************************************************/
/* nvptx_target.hpp                                                       */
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
 * @file nvptx_target.hpp
 * @brief Declares the target of NVIDIA GPUs.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/nvptx_target/nvptx_compiler.hpp>
#include <SushiSYCL/driver/device_target.hpp>

namespace SushiSYCL::Compiler
{
    /// @brief Claims the names `nvidia_gpu_sm_<NN>`, generic or not, and hands their sources to its
    /// compiler.
    class NvptxTarget final : public DeviceTarget
    {
        public:
            /// @brief Takes the folder of NVIDIA's tools; it may be empty.
            explicit NvptxTarget(std::string tools);

            [[nodiscard]] std::string_view spelling() const noexcept override;
            [[nodiscard]] bool claims(std::string_view name) const noexcept override;

            /// @brief Returns the one name whose PTX runs on every GPU from SM 7.5 on.
            [[nodiscard]] std::vector<std::string> portable_names() const override;

            /// @brief Returns a name for each NVIDIA GPU, generic for a generation newer than the
            /// newest architecture known here.
            [[nodiscard]] std::vector<std::string>
            names_on(const std::vector<MachineDevice>& devices) const override;

            /// @brief Returns no macro: a launch on the GPU needs only the name of its kernel.
            [[nodiscard]] std::vector<std::string> host_pass_macros() const override;
            [[nodiscard]] const DeviceCompiler* device_compiler() const noexcept override;

        private:
            NvptxCompiler compiler_; /**< Compiles the kernels. */
    };
} // namespace SushiSYCL::Compiler

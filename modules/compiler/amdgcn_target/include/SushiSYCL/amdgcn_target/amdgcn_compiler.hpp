/**************************************************************************/
/* amdgcn_compiler.hpp                                                    */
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
 * @file amdgcn_compiler.hpp
 * @brief Declares the compile of kernels for AMD GPUs.
 * @author Mustafa Garip
 * @see modules/compiler/amdgcn_target/README.md
 */

#pragma once

#include <string>
#include <string_view>

#include <SushiSYCL/driver/device_compiler.hpp>

namespace SushiSYCL::Compiler
{
    /// @brief Compiles a source to LLVM code and lets AMD's LLVM turn that into a code object.
    class AmdgcnCompiler final : public DeviceCompiler
    {
        public:
            /// @brief Takes the folder that holds AMD's `bin/clang` and device libraries; it may be
            /// empty.
            explicit AmdgcnCompiler(std::string tools);

            [[nodiscard]] PassOptions pass_options(std::string_view name,
                                                   bool has_line_tables) const override;
            [[nodiscard]] DeviceCode finish(const DeviceBuild& build, ProcessRunner& runner,
                                            FileStore& files) const override;

        private:
            std::string tools_; /**< The LLVM folder of AMD's ROCm. */
    };
} // namespace SushiSYCL::Compiler

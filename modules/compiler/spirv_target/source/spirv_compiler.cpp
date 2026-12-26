/**************************************************************************/
/* spirv_compiler.cpp                                                     */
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
 * @file spirv_compiler.cpp
 * @brief Implements the compile of kernels to SPIR-V.
 * @author Mustafa Garip
 * @see modules/compiler/spirv_target/README.md
 */

#include <SushiSYCL/spirv_target/spirv_compiler.hpp>

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include <SushiSYCL/driver/device_tool.hpp>
#include <SushiSYCL/driver/process_runner.hpp>

#include "spirv_group_sizes.hpp"
#include "spirv_instructions.hpp"
#include "spirv_kernels.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns the path of the translator that came with @p front_end.
        std::string translator_of(const std::string& front_end)
        {
            const std::size_t folder = front_end.find_last_of("/\\");
            return folder == std::string::npos ? "llvm-spirv"
                                               : front_end.substr(0, folder + 1) + "llvm-spirv";
        }
    } // namespace

    PassOptions SpirvCompiler::pass_options(std::string_view /*name*/, bool has_line_tables) const
    {
        PassOptions options;
        // The GPU's driver vectorises, so the pass leaves loops as they are.
        options.arguments = {"-triple",
                             "spir64-unknown-unknown",
                             "-O3",
                             "-mrelocation-model",
                             "static",
                             "-mframe-pointer=all",
                             "-ffine-grained-bitfield-accesses",
                             // Inlines functions of up to the cost NVIDIA's pass does.
                             "-mllvm",
                             "-inline-threshold=11000",
                             "-fno-threadsafe-statics",
                             "-Wspir-compat",
                             "-D__SUSHISYCL_TARGET_HEADER__=<SushiSYCL/target_spirv/"
                             "current_target.hpp>"};
        if (has_line_tables)
        {
            options.arguments.insert(options.arguments.end(),
                                     {"-debug-info-kind=line-tables-only", "-dwarf-version=5"});
        }
        options.output_action = "-emit-llvm-bc";
        options.output_suffix = ".bc";
        return options;
    }

    DeviceCode SpirvCompiler::finish(const DeviceBuild& build, ProcessRunner& runner,
                                     FileStore& files) const
    {
        const std::string module_path = build.code_path + ".spv";
        ToolOutput module =
            run_tool({translator_of(build.front_end),
                      {"-spirv-max-version=1.4", "-spirv-debug-info-version=nonsemantic-shader-200",
                       "-spirv-ext=-all,+SPV_EXT_shader_atomic_float_add,+SPV_KHR_expect_assume,"
                       "+SPV_KHR_linkonce_odr,+SPV_KHR_non_semantic_info",
                       "-o", module_path, build.code_path},
                      false},
                     module_path, runner, files);
        if (!module.is_ready())
        {
            return stopped_by(module);
        }
        const std::optional<SpirvInstructions> instructions = SpirvInstructions::read(module.bytes);
        if (!instructions)
        {
            return {{}, {}, 0, "'" + module_path + "' is no SPIR-V module"};
        }
        DeviceCode code;
        code.kernel_names = spirv_kernels(*instructions);
        std::optional<std::string> sized = with_group_sizes(module.bytes, *instructions);
        code.blocks.push_back(
            {{'S', 'P', 'R', 'V'}, sized ? std::move(*sized) : std::move(module.bytes)});
        return code;
    }
} // namespace SushiSYCL::Compiler

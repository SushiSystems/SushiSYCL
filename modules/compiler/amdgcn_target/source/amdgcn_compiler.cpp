/**************************************************************************/
/* amdgcn_compiler.cpp                                                    */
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
 * @file amdgcn_compiler.cpp
 * @brief Implements the compile of kernels for AMD GPUs.
 * @author Mustafa Garip
 * @see modules/compiler/amdgcn_target/README.md
 */

#include <SushiSYCL/amdgcn_target/amdgcn_compiler.hpp>

#include <optional>
#include <utility>
#include <vector>

#include <SushiSYCL/driver/device_tool.hpp>
#include <SushiSYCL/driver/process_runner.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_generic_architectures.hpp>

#include "amdgcn_architecture.hpp"
#include "code_object_kernels.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns the version of the code object: 6 for a generic architecture, which has
        /// none older, and 5 otherwise, which HIP 6 loads.
        std::string code_object_version(std::string_view architecture)
        {
            return TargetAmdgcn::is_generic_architecture(architecture.data(), architecture.size())
                       ? "6"
                       : "5";
        }

        /// @brief Returns the options both compilers need to agree on.
        std::vector<std::string> machine_options(std::string_view architecture)
        {
            return {"-triple",
                    "amdgcn-amd-amdhsa",
                    "-target-cpu",
                    std::string(architecture),
                    "-target-feature",
                    "+wavefrontsize32",
                    "-mcode-object-version=" + code_object_version(architecture),
                    "-mrelocation-model",
                    "pic",
                    "-pic-level",
                    "2"};
        }

        /// @brief Returns the line of AMD's clang that turns the LLVM code at @p input into an
        /// object at @p output.
        Command compile_line(const std::string& tools, std::string_view architecture,
                             const std::string& input, const std::string& output)
        {
            Command command{tools + "/bin/clang", {"-cc1"}, true};
            const std::vector<std::string> machine = machine_options(architecture);
            command.arguments.insert(command.arguments.end(), machine.begin(), machine.end());
            command.arguments.insert(command.arguments.end(),
                                     {"-O3", "-emit-obj", "-vectorize-loops", "-vectorize-slp",
                                      "-mllvm", "-amdgpu-internalize-symbols"});
            const std::string version(architecture.substr(std::string_view("gfx").size()));
            for (const std::string& library :
                 {std::string("ocml"), std::string("oclc_unsafe_math_off"),
                  std::string("oclc_finite_only_off"), "oclc_isa_version_" + version})
            {
                command.arguments.insert(
                    command.arguments.end(),
                    {"-mlink-builtin-bitcode", tools + "/amdgcn/bitcode/" + library + ".bc"});
            }
            command.arguments.insert(command.arguments.end(), {"-o", output, "-x", "ir", input});
            return command;
        }
    } // namespace

    AmdgcnCompiler::AmdgcnCompiler(std::string tools) : tools_(std::move(tools))
    {
    }

    PassOptions AmdgcnCompiler::pass_options(std::string_view name, bool has_line_tables) const
    {
        PassOptions options;
        options.arguments = machine_options(amdgcn_architecture(name));
        // AMD's compiler optimises for the GPU; this level inlines and lowers local memory.
        options.arguments.insert(options.arguments.end(),
                                 {"-O1",
                                  // Without a memcpy to call, LLVM leaves its pass over copies out.
                                  "-mllvm", "-enable-memcpyopt-without-libcalls",
                                  "-fno-threadsafe-statics",
                                  "-D__SUSHISYCL_TARGET_HEADER__=<SushiSYCL/target_amdgcn/"
                                  "current_target.hpp>"});
        if (has_line_tables)
        {
            options.arguments.insert(options.arguments.end(),
                                     {"-debug-info-kind=line-tables-only", "-dwarf-version=5"});
        }
        options.output_action = "-emit-llvm-bc";
        options.output_suffix = ".bc";
        if (tools_.empty())
        {
            options.problem = "'" + std::string(name) +
                              "' needs AMD's compiler and device libraries; name the lib/llvm "
                              "folder of a ROCm as amd_tools in sushisycl.toml or in SY_AMD_TOOLS";
        }
        return options;
    }

    DeviceCode AmdgcnCompiler::finish(const DeviceBuild& build, ProcessRunner& runner,
                                      FileStore& files) const
    {
        const std::string object_path = build.code_path + ".o";
        const std::string linked_path = build.code_path + ".hsaco";
        const ToolOutput object =
            run_tool(compile_line(tools_, amdgcn_architecture(build.target_name), build.code_path,
                                  object_path),
                     object_path, runner, files);
        if (!object.is_ready())
        {
            return stopped_by(object);
        }
        ToolOutput linked = run_tool(
            {tools_ + "/bin/ld.lld",
             // A host header may name a library of the host, which no code object links.
             {"-m", "elf64_amdgpu", "--no-undefined", "--no-dependent-libraries", "-shared", "-o",
              linked_path, object_path},
             true},
            linked_path, runner, files);
        if (!linked.is_ready())
        {
            return stopped_by(linked);
        }
        std::optional<std::vector<std::string>> kernels = code_object_kernels(linked.bytes);
        if (!kernels)
        {
            return {{}, {}, 0, "'" + linked_path + "' is no code object"};
        }
        DeviceCode code;
        code.kernel_names = std::move(*kernels);
        code.blocks.push_back({{'H', 'S', 'A', 'C'}, std::move(linked.bytes)});
        return code;
    }
} // namespace SushiSYCL::Compiler

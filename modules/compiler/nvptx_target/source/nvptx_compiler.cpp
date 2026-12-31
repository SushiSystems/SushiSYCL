/**************************************************************************/
/* nvptx_compiler.cpp                                                     */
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
 * @file nvptx_compiler.cpp
 * @brief Implements the compile of kernels for NVIDIA GPUs.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#include <SushiSYCL/nvptx_target/nvptx_compiler.hpp>

#include <optional>
#include <utility>
#include <vector>

#include <SushiSYCL/driver/device_tool.hpp>
#include <SushiSYCL/driver/file_store.hpp>
#include <SushiSYCL/driver/process_runner.hpp>

#include "nvptx_architecture.hpp"
#include "ptx_entries.hpp"
#include "ptx_group_sizes.hpp"
#include "ptx_loop_ends.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns the options both runs of the front end need to agree on.
        std::vector<std::string> machine_options(const NvptxArchitecture& architecture)
        {
            return {"-triple",
                    "nvptx64-nvidia-cuda",
                    "-target-cpu",
                    std::string(architecture.processor),
                    "-target-feature",
                    std::string(architecture.ptx_feature),
                    "-mrelocation-model",
                    "static",
                    "-no-integrated-as"};
        }

        /// @brief Returns the line that turns the LLVM code of @p build into PTX at @p output.
        Command generate_line(const DeviceBuild& build, const std::string& output)
        {
            Command command{build.front_end, {"-cc1"}, true};
            const std::vector<std::string> machine =
                machine_options(*find_nvptx_architecture(build.target_name));
            command.arguments.insert(command.arguments.end(), machine.begin(), machine.end());
            command.arguments.insert(
                command.arguments.end(),
                {// The first run leaves an unrolled loop two counters; this one keeps one of them.
                 "-O1",
                 // ptxas unrolls only a loop whose last branch leads to its start.
                 "-mllvm", "-disable-block-placement",
                 // LLVM rewrites the addresses of a loop only where that costs less.
                 "-mllvm", "-lsr-drop-solution"});
            if (build.has_line_tables)
            {
                // ptxas reads a file name of one string.
                command.arguments.emplace_back("-fno-dwarf-directory-asm");
            }
            command.arguments.insert(command.arguments.end(),
                                     {"-S", "-o", output, "-x", "ir", build.code_path});
            return command;
        }

        /// @brief Runs the `ptxas` in @p tools over the PTX at @p ptx_path and returns the cubin.
        ToolOutput assemble_cubin(const DeviceBuild& build, const std::string& ptx_path,
                                  const std::string& tools, ProcessRunner& runner, FileStore& files)
        {
            const NvptxArchitecture& architecture = *find_nvptx_architecture(build.target_name);
            const std::string cubin_path = build.code_path + ".cubin";
            Command assemble{tools + "/bin/ptxas",
                             {"-m64", "-arch=" + std::string(architecture.processor), "-O3"},
                             false};
            if (build.has_line_tables)
            {
                assemble.arguments.emplace_back("-lineinfo");
            }
            assemble.arguments.insert(
                assemble.arguments.end(),
                {"-o", files.path_for_tools(cubin_path), files.path_for_tools(ptx_path)});
            return run_tool(assemble, cubin_path, runner, files);
        }
    } // namespace

    NvptxCompiler::NvptxCompiler(std::string tools) : tools_(std::move(tools))
    {
    }

    PassOptions NvptxCompiler::pass_options(std::string_view name, bool has_line_tables) const
    {
        const NvptxArchitecture& architecture = *find_nvptx_architecture(name);
        PassOptions options;
        options.arguments = machine_options(architecture);
        options.arguments.insert(options.arguments.end(),
                                 {"-O3", "-vectorize-loops", "-mframe-pointer=all",
                                  "-fnative-half-type", "-fno-threadsafe-statics",
                                  // Without a memcpy to call, LLVM leaves its pass over copies out.
                                  "-mllvm", "-enable-memcpyopt-without-libcalls",
                                  // For NVIDIA, LLVM inlines functions of eleven times this cost.
                                  "-mllvm", "-inline-threshold=1000",
                                  std::string(architecture.cuda_macro),
                                  "-D__SUSHISYCL_TARGET_HEADER__=<SushiSYCL/target_nvptx/"
                                  "current_target.hpp>"});
        if (has_line_tables)
        {
            // ptxas optimises code with line directives alone.
            options.arguments.insert(options.arguments.end(),
                                     {"-debug-info-kind=line-directives-only", "-dwarf-version=2"});
        }
        if (tools_.empty())
        {
            options.problem = "'" + std::string(name) +
                              "' needs NVIDIA's ptxas and libdevice; name the folder that holds "
                              "bin/ptxas as nvidia_tools in sushisycl.toml or in SY_NVIDIA_TOOLS";
        }
        else
        {
            options.arguments.insert(
                options.arguments.end(),
                {"-mlink-builtin-bitcode", tools_ + "/nvvm/libdevice/libdevice.10.bc"});
        }
        options.output_action = "-emit-llvm-bc";
        options.output_suffix = ".bc";
        return options;
    }

    DeviceCode NvptxCompiler::finish(const DeviceBuild& build, ProcessRunner& runner,
                                     FileStore& files) const
    {
        const std::string ptx_path = build.code_path + ".ptx";
        ToolOutput ptx = run_tool(generate_line(build, ptx_path), ptx_path, runner, files);
        if (!ptx.is_ready())
        {
            return stopped_by(ptx);
        }
        DeviceCode code;
        code.kernel_names = ptx_entries(ptx.bytes);
        if (code.kernel_names.empty())
        {
            return code;
        }
        bool is_rewritten = false;
        for (const auto& rewrite : {with_group_sizes, with_loop_ends})
        {
            if (std::optional<std::string> text = rewrite(ptx.bytes))
            {
                ptx.bytes = std::move(*text);
                is_rewritten = true;
            }
        }
        if (is_rewritten && !files.write(ptx_path, ptx.bytes))
        {
            return {{}, {}, 0, "'" + ptx_path + "' cannot be written"};
        }

        if (!is_generic_nvptx_target(build.target_name))
        {
            ToolOutput cubin = assemble_cubin(build, ptx_path, tools_, runner, files);
            if (!cubin.is_ready())
            {
                return stopped_by(cubin);
            }
            code.blocks.push_back({{'C', 'U', 'B', 'N'}, std::move(cubin.bytes)});
        }
        code.blocks.push_back({{'P', 'T', 'X', ' '}, std::move(ptx.bytes)});
        return code;
    }
} // namespace SushiSYCL::Compiler

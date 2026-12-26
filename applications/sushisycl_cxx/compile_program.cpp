/**************************************************************************/
/* compile_program.cpp                                                    */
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
 * @file compile_program.cpp
 * @brief Defines what `sushisycl++` does once its entry point has read the arguments.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#include "compile_program.hpp"

#include <filesystem>
#include <memory>
#include <optional>
#include <ostream>

#include <SushiSYCL/amdgcn_target/amdgcn_target.hpp>
#include <SushiSYCL/driver/compile_driver.hpp>
#include <SushiSYCL/driver/system_file_store.hpp>
#include <SushiSYCL/driver/system_process_runner.hpp>
#include <SushiSYCL/driver/target_table.hpp>
#include <SushiSYCL/host_target/host_target.hpp>
#include <SushiSYCL/nvptx_target/nvptx_target.hpp>
#include <SushiSYCL/plugin_loader/plugin_folder.hpp>
#include <SushiSYCL/spirv_target/spirv_target.hpp>

#include "backend_devices.hpp"
#include "printed_plugin_report.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns the folder of the headers device passes read first, or an empty name.
        std::string device_headers_of(const std::string& program_folder)
        {
            return program_folder.empty() ? "" : program_folder + "/sushisycl_device_headers";
        }

        /// @brief Returns the path UTF-8 @p text names.
        std::filesystem::path to_path(const std::string& text)
        {
            return {std::u8string(text.begin(), text.end())};
        }
    } // namespace

    int compile_program(const std::vector<std::string>& arguments,
                        const std::string& program_folder, const VariableReader& read_variable,
                        std::ostream& output, std::ostream& errors)
    {
        SystemFileStore files;
        const std::optional<std::string> file =
            program_folder.empty() ? std::nullopt : files.read(program_folder + "/sushisycl.toml");
        const ReadSettings read = file ? read_driver_settings(*file) : ReadSettings{};
        if (!read.problem.empty())
        {
            errors << "sushisycl++: error: " << read.problem << '\n';
            return 1;
        }
        const DriverSettings settings = with_variables(read.settings, read_variable);

        const HostTarget host;
        const NvptxTarget nvptx(settings.nvidia_tools);
        const AmdgcnTarget amdgcn(settings.amd_tools);
        const SpirvTarget spirv;
        Runtime::PluginFolder plugins(to_path(program_folder) / to_path(settings.plugins),
                                      std::make_unique<PrintedPluginReport>(errors));
        BackendDevices devices(plugins);
        const TargetTable targets({&host, &nvptx, &amdgcn, &spirv}, devices);
        SystemProcessRunner runner;
        const CompileDriver driver(targets, runner, files, device_headers_of(program_folder));

        const CompileOutcome outcome = driver.run(arguments, settings.front_end);
        output << outcome.output;
        errors << outcome.messages;
        if (!outcome.problem.empty())
        {
            errors << "sushisycl++: error: " << outcome.problem << '\n';
        }
        if (!outcome.note.empty())
        {
            errors << "sushisycl++: note: " << outcome.note << '\n';
        }
        return outcome.exit_code;
    }
} // namespace SushiSYCL::Compiler

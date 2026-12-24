/**************************************************************************/
/* device_tool.cpp                                                        */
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
 * @file device_tool.cpp
 * @brief Implements the run of a target's own tool.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/device_tool.hpp>

#include <optional>
#include <utility>

#include <SushiSYCL/driver/file_store.hpp>
#include <SushiSYCL/driver/process_runner.hpp>

namespace SushiSYCL::Compiler
{
    bool ToolOutput::is_ready() const noexcept
    {
        return exit_code == 0 && problem.empty();
    }

    ToolOutput read_output(const std::string& path, const FileStore& files)
    {
        std::optional<std::string> bytes = files.read(path);
        if (!bytes)
        {
            return {{}, 0, "cannot read '" + path + "', which holds the device code"};
        }
        return {std::move(*bytes), 0, {}};
    }

    ToolOutput run_tool(const Command& command, const std::string& path, ProcessRunner& runner,
                        const FileStore& files)
    {
        const ProcessOutcome outcome = runner.run(command);
        if (!outcome.problem.empty())
        {
            return {{}, 0, "cannot start '" + command.program + "': " + outcome.problem};
        }
        if (outcome.exit_code != 0)
        {
            return {{}, outcome.exit_code, {}};
        }
        return read_output(path, files);
    }

    DeviceCode stopped_by(const ToolOutput& output)
    {
        return {{}, {}, output.exit_code, output.problem};
    }
} // namespace SushiSYCL::Compiler

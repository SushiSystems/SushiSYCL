/**************************************************************************/
/* device_tool.hpp                                                        */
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
 * @file device_tool.hpp
 * @brief Declares how a target runs a tool of its own on the code of a pass.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>

#include <SushiSYCL/driver/device_compiler.hpp>

namespace SushiSYCL::Compiler
{
    struct Command;

    /// @brief Holds the file a tool wrote, or what stopped the tool.
    struct ToolOutput
    {
            std::string bytes;   /**< The bytes of the file. */
            int exit_code = 0;   /**< Is not 0 when the tool refused its input and said why. */
            std::string problem; /**< Says what else went wrong; empty when nothing did. */

            /// @brief Returns whether `bytes` holds what the tool wrote.
            [[nodiscard]] bool is_ready() const noexcept;
    };

    /// @brief Reads the file at @p path, which the pass or a tool wrote.
    [[nodiscard]] ToolOutput read_output(const std::string& path, const FileStore& files);

    /// @brief Runs @p command and reads the file it writes at @p path.
    [[nodiscard]] ToolOutput run_tool(const Command& command, const std::string& path,
                                      ProcessRunner& runner, const FileStore& files);

    /// @brief Returns the outcome of a build that @p output stopped.
    [[nodiscard]] DeviceCode stopped_by(const ToolOutput& output);
} // namespace SushiSYCL::Compiler

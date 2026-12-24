/**************************************************************************/
/* device_compiler.hpp                                                    */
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
 * @file device_compiler.hpp
 * @brief Declares what the driver asks of a target that has a device pass.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/device_image/image.hpp>

namespace SushiSYCL::Compiler
{
    class FileStore;
    class ProcessRunner;

    /// @brief Holds what a target adds to the front end's line.
    struct PassOptions
    {
            std::vector<std::string> arguments; /**< Names the machine and how its code is made. */
            std::string output_action;          /**< The option that says what the pass writes. */
            std::string output_suffix;          /**< Ends the name of the file the pass writes. */
            std::string problem;                /**< Says why there is no pass; empty when there is. */
    };

    /// @brief Holds what the front end made for one target.
    struct DeviceBuild
    {
            std::string target_name;      /**< Names the target as the line spells it. */
            std::string front_end;        /**< The clang++ that ran the pass. */
            std::string code_path;        /**< The file the pass wrote. */
            bool has_line_tables = false; /**< Says whether the code maps to lines of the source. */
    };

    /// @brief Holds one form of a source's device code.
    struct CodeBlock
    {
            DeviceImage::PayloadKind kind{}; /**< Tells the target's plugin what the bytes are. */
            std::string bytes;               /**< Holds the code. */
    };

    /// @brief Holds the device code of one source for one target.
    struct DeviceCode
    {
            std::vector<std::string> kernel_names; /**< Names the kernels; none without a kernel. */
            std::vector<CodeBlock> blocks;         /**< Lists the forms, the preferred one first. */
            int exit_code = 0;   /**< Is not 0 when a tool refused the code and said why. */
            std::string problem; /**< Says what stopped the build; empty when nothing did. */
    };

    /// @brief Turns a SYCL source into the code of one kind of device.
    class DeviceCompiler
    {
        public:
            virtual ~DeviceCompiler() = default;

            /**
             * @brief Returns what the front end's line needs for the target @p name.
             * @param has_line_tables Whether the code maps to lines of the source.
             */
            [[nodiscard]] virtual PassOptions pass_options(std::string_view name,
                                                           bool has_line_tables) const = 0;

            /**
             * @brief Makes the forms the device loads from what the front end wrote.
             * @param runner Starts the target's own tools.
             * @param files Holds the pass's file; a new file goes beside it.
             */
            [[nodiscard]] virtual DeviceCode finish(const DeviceBuild& build, ProcessRunner& runner,
                                                    FileStore& files) const = 0;
    };
} // namespace SushiSYCL::Compiler

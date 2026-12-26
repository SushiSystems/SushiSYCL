/**************************************************************************/
/* driver_settings.hpp                                                    */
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
 * @file driver_settings.hpp
 * @brief Declares the settings of an installed driver and their file.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <functional>
#include <string>
#include <string_view>

namespace SushiSYCL::Compiler
{
    /// @brief Holds the paths of the tools the driver starts; each may be empty.
    struct DriverSettings
    {
            std::string front_end;    /**< The clang++ of a line that names none. */
            std::string nvidia_tools; /**< The folder with NVIDIA's `ptxas` and libdevice. */
            std::string amd_tools;    /**< The LLVM folder of AMD's ROCm. */
            std::string plugins;      /**< The folder of the backends, from that of the program. */
    };

    /// @brief Holds the settings read from a file, or why it was refused.
    struct ReadSettings
    {
            DriverSettings settings; /**< The settings the file names. */
            std::string problem;     /**< One line for the user; empty when the file was read. */
    };

    /// @brief Returns the value of an environment variable, or an empty text without one.
    using VariableReader = std::function<std::string(const char* name)>;

    /// @brief Reads the text of a `sushisycl.toml`.
    [[nodiscard]] ReadSettings read_driver_settings(std::string_view text);

    /// @brief Returns @p settings with each one replaced that has a variable set.
    [[nodiscard]] DriverSettings with_variables(DriverSettings settings,
                                                const VariableReader& read_variable);
} // namespace SushiSYCL::Compiler

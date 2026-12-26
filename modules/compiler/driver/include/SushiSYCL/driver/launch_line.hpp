/**************************************************************************/
/* launch_line.hpp                                                        */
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
 * @file launch_line.hpp
 * @brief Declares the options `sushisycl++` takes before the compile line.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <vector>

namespace SushiSYCL::Compiler
{
    /// @brief Holds the driver's own options and the compile line that follows them.
    struct LaunchLine
    {
            std::string front_end; /**< The clang++ `--front-end` names; empty without it. */
            std::vector<std::string>
                passthrough_launcher; /**< Each `--passthrough-launcher` word, in order. */
            std::string
                compiler; /**< The compiler after `--launch`; empty on a line typed by hand. */
            std::vector<std::string>
                expanded_targets; /**< The names `--expand-targets` lists; empty without it. */
            std::vector<std::string> arguments; /**< The arguments of the compile line. */
            std::string problem; /**< Says why the line was refused; empty when it was not. */
    };

    /// @brief Splits the arguments of `sushisycl++` into its own options and the compile line.
    [[nodiscard]] LaunchLine parse_launch_line(const std::vector<std::string>& arguments);
} // namespace SushiSYCL::Compiler

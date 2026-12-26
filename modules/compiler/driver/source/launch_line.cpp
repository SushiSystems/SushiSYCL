/**************************************************************************/
/* launch_line.cpp                                                        */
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
 * @file launch_line.cpp
 * @brief Defines the options `sushisycl++` takes before the compile line.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/launch_line.hpp>

#include <algorithm>
#include <array>
#include <string_view>

#include "target_names.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Holds one of the driver's own options, which all take a value.
        struct LaunchOption
        {
                std::string_view name;  /**< Is its spelling on the line. */
                std::string_view value; /**< Says what stands after it, for messages. */
                /// @brief Keeps the value, which is not empty, and returns whether it is one.
                bool (*store)(const std::string& value, LaunchLine& line);
        };

        constexpr std::string_view K_PROGRAM = "the path of a program";

        /// @brief Lists the driver's own options.
        constexpr std::array<LaunchOption, 4> K_OPTIONS{{
            {"--front-end", K_PROGRAM,
             [](const std::string& value, LaunchLine& line)
             {
                 line.front_end = value;
                 return true;
             }},
            {"--passthrough-launcher", K_PROGRAM,
             [](const std::string& value, LaunchLine& line)
             {
                 line.passthrough_launcher.push_back(value);
                 return true;
             }},
            {"--launch", K_PROGRAM,
             [](const std::string& value, LaunchLine& line)
             {
                 line.compiler = value;
                 return true;
             }},
            {"--expand-targets", "a list of targets",
             [](const std::string& value, LaunchLine& line)
             {
                 line.expanded_targets = split_target_names(value);
                 return !line.expanded_targets.empty();
             }},
        }};
    } // namespace

    LaunchLine parse_launch_line(const std::vector<std::string>& arguments)
    {
        LaunchLine line;
        auto argument = arguments.begin();
        while (argument != arguments.end() && line.compiler.empty())
        {
            const auto option = std::ranges::find(K_OPTIONS, *argument, &LaunchOption::name);
            if (option == K_OPTIONS.end())
            {
                break;
            }
            ++argument;
            if (argument == arguments.end() || argument->empty() || !option->store(*argument, line))
            {
                line.problem = std::string(option->name) + " needs " + std::string(option->value) +
                               " after it";
                return line;
            }
            ++argument;
        }
        line.arguments.assign(argument, arguments.end());
        return line;
    }
} // namespace SushiSYCL::Compiler

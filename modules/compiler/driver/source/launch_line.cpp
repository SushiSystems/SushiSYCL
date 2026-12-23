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

#include <string_view>
#include <utility>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::string_view K_FRONT_END = "--front-end";
        constexpr std::string_view K_PASSTHROUGH_LAUNCHER = "--passthrough-launcher";
        constexpr std::string_view K_LAUNCH = "--launch";

        /// @brief Stores the value of one of the driver's own options.
        void store_value(LaunchLine& line, std::string_view option, const std::string& value)
        {
            if (option == K_FRONT_END)
            {
                line.front_end = value;
            }
            else if (option == K_PASSTHROUGH_LAUNCHER)
            {
                line.passthrough_launcher.push_back(value);
            }
            else
            {
                line.compiler = value;
            }
        }
    } // namespace

    LaunchLine parse_launch_line(const std::vector<std::string>& arguments)
    {
        LaunchLine line;
        auto argument = arguments.begin();
        while (argument != arguments.end() && line.compiler.empty() &&
               (*argument == K_FRONT_END || *argument == K_PASSTHROUGH_LAUNCHER ||
                *argument == K_LAUNCH))
        {
            const std::string& option = *argument;
            ++argument;
            if (argument == arguments.end() || argument->empty())
            {
                line.problem = option + " needs the path of a program after it";
                return line;
            }
            store_value(line, option, *argument);
            ++argument;
        }
        line.arguments.assign(argument, arguments.end());
        return line;
    }
} // namespace SushiSYCL::Compiler

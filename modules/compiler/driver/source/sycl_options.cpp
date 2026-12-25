/**************************************************************************/
/* sycl_options.cpp                                                       */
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
 * @file sycl_options.cpp
 * @brief Defines the SYCL options of a compile line.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/sycl_options.hpp>

#include <algorithm>
#include <array>
#include <string_view>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::string_view K_TARGETS_OPTION = "-fsycl-targets=";
        constexpr std::string_view K_LINE_TABLES_OPTION = "-fsycl-device-line-tables";

        /// @brief The options that hand the next argument to another tool as it is.
        constexpr std::array<std::string_view, 5> K_FORWARDING_OPTIONS{
            "-Xclang", "-Xpreprocessor", "-Xassembler", "-Xlinker", "-mllvm"};

        /// @brief Returns the names a comma separates in @p list, without the empty ones.
        std::vector<std::string> split_names(std::string_view list)
        {
            std::vector<std::string> names;
            while (!list.empty())
            {
                const std::string_view name = list.substr(0, list.find(','));
                if (!name.empty())
                {
                    names.emplace_back(name);
                }
                list.remove_prefix(std::min(name.size() + 1, list.size()));
            }
            return names;
        }

        /// @brief Takes one argument that is an option of its own, not the value of another.
        void take_option(const std::string& argument, SyclOptions& options)
        {
            if (argument == "-fsycl" || argument == "-fno-sycl")
            {
                options.enabled = argument == "-fsycl";
            }
            else if (argument.starts_with(K_TARGETS_OPTION))
            {
                options.targets =
                    split_names(std::string_view(argument).substr(K_TARGETS_OPTION.size()));
            }
            else if (argument == K_LINE_TABLES_OPTION)
            {
                options.has_device_line_tables = true;
            }
            else if (argument.starts_with("-fsycl-") || argument.starts_with("-fno-sycl-"))
            {
                if (options.unknown_option.empty())
                {
                    options.unknown_option = argument;
                }
            }
            else
            {
                options.other_arguments.push_back(argument);
            }
        }
    } // namespace

    SyclOptions parse_sycl_options(const std::vector<std::string>& arguments)
    {
        SyclOptions options;
        auto argument = arguments.begin();
        while (argument != arguments.end() && *argument != "--")
        {
            take_option(*argument, options);
            const bool forwards = std::ranges::contains(K_FORWARDING_OPTIONS, *argument);
            ++argument;
            if (forwards && argument != arguments.end())
            {
                options.other_arguments.push_back(*argument);
                ++argument;
            }
        }
        options.other_arguments.insert(options.other_arguments.end(), argument, arguments.end());
        return options;
    }
} // namespace SushiSYCL::Compiler

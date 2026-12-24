/**************************************************************************/
/* run_options.cpp                                                        */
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
 * @file run_options.cpp
 * @brief Implements the options, each a name and a number behind it.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#include "run_options.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <system_error>

namespace LaunchBenchmark
{
    namespace
    {
        /// @brief Describes one option.
        struct Option
        {
                std::string_view name;            /**< Is what the command line calls it. */
                std::size_t RunOptions::* number; /**< Is where its number goes. */
                std::size_t least;                /**< Is the smallest number it takes. */
        };

        constexpr std::array K_OPTIONS{
            Option{"--samples", &RunOptions::samples, 1},
            Option{"--warm-ups", &RunOptions::warm_ups, 0},
            Option{"--launches", &RunOptions::launches, 1},
            Option{"--group-size", &RunOptions::group_size, 1},
        };

        /// @brief Reads the whole of @p text as a number into @p number.
        /// @return False for anything else than one, and for one below @p least.
        bool read_number(std::string_view text, std::size_t least, std::size_t& number)
        {
            const char* const end = text.data() + text.size();
            const std::from_chars_result read = std::from_chars(text.data(), end, number);
            return read.ec == std::errc() && read.ptr == end && number >= least;
        }

        /// @brief Returns the names of all options for the message about an unknown one.
        std::string known_names()
        {
            std::string names;
            for (const Option& option : K_OPTIONS)
            {
                names += names.empty() ? "" : ", ";
                names += option.name;
            }
            return names;
        }
    } // namespace

    ParsedOptions parse_options(const std::vector<std::string_view>& arguments)
    {
        ParsedOptions parsed;
        for (std::size_t place = 0; place < arguments.size(); place += 2)
        {
            const std::string name(arguments[place]);
            const auto option = std::ranges::find(K_OPTIONS, arguments[place], &Option::name);
            if (option == K_OPTIONS.end())
            {
                parsed.error = "unknown option " + name + "; there is " + known_names();
                return parsed;
            }
            if (place + 1 == arguments.size() ||
                !read_number(arguments[place + 1], option->least, parsed.options.*option->number))
            {
                parsed.error =
                    name + " takes a number from " + std::to_string(option->least) + " on";
                return parsed;
            }
        }
        return parsed;
    }
} // namespace LaunchBenchmark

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
 * @brief Implements the command line of the benchmark.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include "run_options.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <optional>
#include <system_error>
#include <utility>

namespace CompileTimeBenchmark
{
    namespace
    {
        /// @brief Holds what the options have said so far.
        struct Reading
        {
                RunOptions options;       /**< Is what the run will measure. */
                bool has_trees = false;   /**< Says that a `--tree` was read. */
                bool has_sources = false; /**< Says that a `--source` was read. */
        };

        /// @brief Splits `name=value`, or returns nothing when either is missing.
        std::optional<std::pair<std::string, std::string>> named_value(std::string_view text)
        {
            const std::size_t equals = text.find('=');
            if (equals == std::string_view::npos || equals == 0 || equals + 1 == text.size())
            {
                return std::nullopt;
            }
            return std::pair(std::string(text.substr(0, equals)),
                             std::string(text.substr(equals + 1)));
        }

        /// @brief Adds the tree `name=folder`.
        bool read_tree(std::string_view text, Reading& reading)
        {
            const auto named = named_value(text);
            if (!named)
            {
                return false;
            }
            if (!std::exchange(reading.has_trees, true))
            {
                reading.options.trees.clear();
            }
            reading.options.trees.push_back({named->first, named->second, ""});
            return true;
        }

        /// @brief Gives the tree `name` the launcher after the equals sign.
        bool read_launcher(std::string_view text, Reading& reading)
        {
            const auto named = named_value(text);
            if (!named)
            {
                return false;
            }
            const auto tree = std::ranges::find(reading.options.trees, named->first, &Tree::name);
            if (tree == reading.options.trees.end())
            {
                return false;
            }
            tree->launcher = named->second;
            return true;
        }

        /// @brief Adds the end of a source's path.
        bool read_source(std::string_view text, Reading& reading)
        {
            if (!std::exchange(reading.has_sources, true))
            {
                reading.options.sources.clear();
            }
            reading.options.sources.emplace_back(text);
            return !text.empty();
        }

        /// @brief Reads the number of samples.
        bool read_samples(std::string_view text, Reading& reading)
        {
            const char* const end = text.data() + text.size();
            const std::from_chars_result read =
                std::from_chars(text.data(), end, reading.options.samples);
            return read.ec == std::errc() && read.ptr == end && reading.options.samples >= 1;
        }

        /// @brief Reads the path of the results.
        bool read_results(std::string_view text, Reading& reading)
        {
            reading.options.results = text;
            return !text.empty();
        }

        /// @brief Describes one option.
        struct Option
        {
                std::string_view name;                    /**< Is what the command line calls it. */
                bool (*read)(std::string_view, Reading&); /**< Reads its value; false refuses it. */
                std::string_view takes;                   /**< Says what the value has to be. */
        };

        constexpr std::array K_OPTIONS{
            Option{"--tree", read_tree, "a name and a build tree, as in dpcpp=build/default-debug"},
            Option{"--launcher", read_launcher,
                   "the name of a --tree before it and a command, as in sushisycl=<command>"},
            Option{"--source", read_source, "the end of a source's path"},
            Option{"--samples", read_samples, "a number from 1 on"},
            Option{"--results", read_results, "the path of a file"},
        };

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

    ParsedOptions parse_options(const std::vector<std::string_view>& arguments,
                                const RunOptions& defaults)
    {
        Reading reading{defaults};
        for (std::size_t place = 0; place < arguments.size(); place += 2)
        {
            const std::string name(arguments[place]);
            const auto option = std::ranges::find(K_OPTIONS, arguments[place], &Option::name);
            if (option == K_OPTIONS.end())
            {
                return {defaults, "unknown option " + name + "; there is " + known_names()};
            }
            if (place + 1 == arguments.size() || !option->read(arguments[place + 1], reading))
            {
                return {defaults, name + " takes " + std::string(option->takes)};
            }
        }
        return {std::move(reading.options), ""};
    }
} // namespace CompileTimeBenchmark

/**************************************************************************/
/* compile_case.cpp                                                       */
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
 * @file compile_case.cpp
 * @brief Implements the compile of one source as one build tree does it.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include "compile_case.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>

#include "command_words.hpp"

namespace CompileTimeBenchmark
{
    namespace
    {
        /// @brief Returns @p path with forward slashes.
        std::string with_slashes(std::string_view path)
        {
            std::string text(path);
            std::ranges::replace(text, '\\', '/');
            return text;
        }

        /// @brief Returns whether @p path is @p end or ends with it after a slash.
        bool ends_with_path(const std::string& path, const std::string& end)
        {
            return path == end || path.ends_with("/" + end);
        }

        /// @brief Returns the part of @p path after its last slash.
        std::string file_name(const std::string& path)
        {
            return path.substr(path.rfind('/') + 1);
        }

        /// @brief Returns nothing found, and why.
        FoundCase refused(std::string problem)
        {
            return {{}, std::move(problem)};
        }
    } // namespace

    FoundCase find_case(const Tree& tree, const std::vector<CompileEntry>& entries,
                        std::string_view source, const std::string& object)
    {
        const std::string end = with_slashes(source);
        const auto matches = [&end](const CompileEntry& entry)
        {
            return ends_with_path(with_slashes(entry.file), end);
        };
        const auto entry = std::ranges::find_if(entries, matches);
        if (entry == entries.end())
        {
            return refused(tree.name + " compiles no " + end);
        }
        if (std::ranges::any_of(std::next(entry), entries.end(), matches))
        {
            return refused(tree.name + " compiles more than one " + end +
                           "; give more of its path");
        }
        std::vector<std::string> words = split_command_line(entry->command);
        const auto output = std::ranges::find(words, "-o");
        if (output == words.end() || std::next(output) == words.end())
        {
            return refused(tree.name + " names no object for " + end);
        }
        *std::next(output) = object;
        if (std::ranges::find(words, "-fsycl") != words.end())
        {
            const std::vector<std::string> launcher = split_command_line(tree.launcher);
            words.insert(words.begin(), launcher.begin(), launcher.end());
        }
        CompileCase compile{file_name(end), tree.name, entry->directory, {}};
        compile.command.program = words.front();
        compile.command.arguments.assign(std::next(words.begin()), words.end());
        return {std::move(compile), ""};
    }
} // namespace CompileTimeBenchmark

/**************************************************************************/
/* run_options.hpp                                                        */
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
 * @file run_options.hpp
 * @brief Declares what the command line of the benchmark sets.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace CompileTimeBenchmark
{
    /// @brief Holds one build tree whose compile lines are timed.
    struct Tree
    {
            std::string name;     /**< Is what the printed lines call it. */
            std::string folder;   /**< Holds its `compile_commands.json`. */
            std::string launcher; /**< Is what starts its lines with `-fsycl`; may be empty. */

            /// @brief Compares every field.
            [[nodiscard]] bool operator==(const Tree&) const = default;
    };

    /// @brief Holds what a run measures.
    struct RunOptions
    {
            std::vector<Tree> trees;          /**< Take turns, one sample each. */
            std::vector<std::string> sources; /**< Are the ends of the paths of the sources. */
            std::size_t samples = 3;          /**< Counts the timed compiles of each line. */
            std::string results = {};         /**< Is the file of the lines; empty prints them. */
    };

    /// @brief Holds the options, or why the command line was refused.
    struct ParsedOptions
    {
            RunOptions options; /**< Are the defaults where the line says nothing. */
            std::string error;  /**< Is empty when the line was read. */
    };

    /**
     * @brief Reads the arguments after the program's name over @p defaults.
     *
     * The first `--tree` and the first `--source` replace those of the defaults.
     */
    [[nodiscard]] ParsedOptions parse_options(const std::vector<std::string_view>& arguments,
                                              const RunOptions& defaults);
} // namespace CompileTimeBenchmark

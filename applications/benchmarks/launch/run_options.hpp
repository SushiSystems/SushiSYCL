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
 * @brief Declares what the command line of the launch benchmark sets.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace LaunchBenchmark
{
    /// @brief Holds the numbers a run depends on.
    struct RunOptions
    {
            std::size_t samples = 100;   /**< `--samples`: the timed samples of each path. */
            std::size_t warm_ups = 10;   /**< `--warm-ups`: the untimed samples before them. */
            std::size_t launches = 200;  /**< `--launches`: the launches of one sample. */
            std::size_t group_size = 64; /**< `--group-size`: the work-items of the one group. */
    };

    /// @brief Holds the options, or why there are none.
    struct ParsedOptions
    {
            RunOptions options; /**< Holds them when `error` is empty. */
            std::string error;  /**< Says what is wrong with the command line, or is empty. */
    };

    /// @brief Reads @p arguments, the command line without the name of the program.
    [[nodiscard]] ParsedOptions parse_options(const std::vector<std::string_view>& arguments);
} // namespace LaunchBenchmark

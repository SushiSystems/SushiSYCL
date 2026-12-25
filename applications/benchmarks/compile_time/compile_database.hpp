/**************************************************************************/
/* compile_database.hpp                                                   */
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
 * @file compile_database.hpp
 * @brief Declares the reader of the compile commands a CMake build tree exports.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace CompileTimeBenchmark
{
    /// @brief Holds how a build tree compiles one source.
    struct CompileEntry
    {
            std::string directory; /**< Is the folder the command runs in. */
            std::string command;   /**< Is the whole line, quoted for the system. */
            std::string file;      /**< Is the path of the source. */
    };

    /// @brief Holds the entries of a database, or why it was refused.
    struct CompileDatabase
    {
            std::vector<CompileEntry> entries; /**< Are in the order of the file. */
            std::string problem;               /**< Is empty when the text was read. */
    };

    /**
     * @brief Reads the text of a `compile_commands.json` as CMake writes it.
     *
     * That is an array of objects whose values are strings; the reader refuses any other value.
     */
    [[nodiscard]] CompileDatabase read_compile_database(std::string_view text);
} // namespace CompileTimeBenchmark

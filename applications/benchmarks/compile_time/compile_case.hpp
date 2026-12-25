/**************************************************************************/
/* compile_case.hpp                                                       */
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
 * @file compile_case.hpp
 * @brief Declares the compile of one source as one build tree does it.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/driver/process_runner.hpp>

#include "compile_database.hpp"
#include "run_options.hpp"

namespace CompileTimeBenchmark
{
    /// @brief Holds one compile that is timed.
    struct CompileCase
    {
            std::string source;                   /**< Is the name of the source's file. */
            std::string tree;                     /**< Is the name of the build tree. */
            std::string directory;                /**< Is the folder the command runs in. */
            SushiSYCL::Compiler::Command command; /**< Compiles the source to the run's object. */
    };

    /// @brief Holds the compile of a source, or why the tree has none.
    struct FoundCase
    {
            CompileCase compile; /**< Is empty when there is a problem. */
            std::string problem; /**< Is empty when the source was found. */
    };

    /**
     * @brief Finds the source whose path ends with @p source among the entries of @p tree.
     *
     * The compile writes its object to @p object instead of the tree. The launcher of @p tree goes
     * before a line with `-fsycl`, since a compile database leaves launchers out.
     */
    [[nodiscard]] FoundCase find_case(const Tree& tree, const std::vector<CompileEntry>& entries,
                                      std::string_view source, const std::string& object);
} // namespace CompileTimeBenchmark

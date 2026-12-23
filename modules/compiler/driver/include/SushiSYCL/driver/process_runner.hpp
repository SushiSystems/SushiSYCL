/**************************************************************************/
/* process_runner.hpp                                                     */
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
 * @file process_runner.hpp
 * @brief Declares the interface that starts the programs of a compile.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <vector>

namespace SushiSYCL::Compiler
{
    /// @brief Holds a program to start and its arguments, all in UTF-8.
    struct Command
    {
            std::string program;                /**< Path of the program, or its name on PATH. */
            std::vector<std::string> arguments; /**< The arguments, without any quoting. */
            bool reads_response_files =
                false; /**< Says that the program takes its arguments from an `@file` too. */
    };

    /// @brief Holds what became of a started program.
    struct ProcessOutcome
    {
            int exit_code = 0; /**< The program's; 128 plus the number of a signal that ended it. */
            std::string problem; /**< Says why the program did not start; empty when it ran. */
    };

    /// @brief Starts programs and waits for them.
    class ProcessRunner
    {
        public:
            virtual ~ProcessRunner() = default;

            /**
             * @brief Runs @p command to its end.
             *
             * The program shares this process's streams, environment and working directory.
             */
            [[nodiscard]] virtual ProcessOutcome run(const Command& command) = 0;
    };
} // namespace SushiSYCL::Compiler

/**************************************************************************/
/* system_process_runner.hpp                                              */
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
 * @file system_process_runner.hpp
 * @brief Declares the process runner of the operating system.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <SushiSYCL/driver/process_runner.hpp>

namespace SushiSYCL::Compiler
{
    /// @brief Starts programs through the operating system.
    class SystemProcessRunner final : public ProcessRunner
    {
        public:
            /**
             * @brief Runs @p command to its end.
             *
             * On Windows a line too long for the system goes through a temporary response file
             * when the program reads one.
             */
            [[nodiscard]] ProcessOutcome run(const Command& command) override;

            /// @brief Runs @p command and reads its standard error through a pipe.
            [[nodiscard]] CapturedRun capture(const Command& command) override;

            /// @brief Starts @p command with the file at @p errors_path as its standard error.
            [[nodiscard]] StartedRun start(const Command& command,
                                           const std::string& errors_path) override;
    };
} // namespace SushiSYCL::Compiler

/**************************************************************************/
/* scripted_runner.hpp                                                    */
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
 * @file scripted_runner.hpp
 * @brief Declares a process runner that starts nothing for the tests of the compiler driver.
 * @author Mustafa Garip
 * @see tests/compiler/scripted_runner.hpp/README.md
 */

#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SushiSYCL/driver/process_runner.hpp>

/// @brief Records every command and answers it with a function of the test.
class ScriptedRunner final : public SushiSYCL::Compiler::ProcessRunner
{
    public:
        /// @brief Answers a command as its program would.
        using Program = std::function<SushiSYCL::Compiler::ProcessOutcome(
            const SushiSYCL::Compiler::Command& command)>;

        /// @brief Takes what stands for every program.
        explicit ScriptedRunner(Program program) : program_(std::move(program))
        {
        }

        SushiSYCL::Compiler::ProcessOutcome
        run(const SushiSYCL::Compiler::Command& command) override
        {
            commands.push_back(command);
            return program_(command);
        }

        /// @brief Returns `errors` as what the program wrote.
        SushiSYCL::Compiler::CapturedRun
        capture(const SushiSYCL::Compiler::Command& command) override
        {
            captured.push_back(command);
            return {program_(command), errors};
        }

        /// @brief Answers the program when it is waited for, and counts it in `ended` otherwise.
        SushiSYCL::Compiler::StartedRun start(const SushiSYCL::Compiler::Command& command,
                                              const std::string& errors_path) override
        {
            if (!start_problem.empty())
            {
                return {nullptr, start_problem};
            }
            commands.push_back(command);
            errors_paths.push_back(errors_path);
            return {std::make_unique<ScriptedProgram>(*this, command), {}};
        }

        std::vector<SushiSYCL::Compiler::Command> commands; /**< What was run, in order. */
        std::vector<SushiSYCL::Compiler::Command> captured; /**< What was captured, in order. */
        std::vector<std::string> errors_paths; /**< Where started programs write their errors. */
        std::string errors;                    /**< What every captured program writes. */
        std::string start_problem; /**< Why no program starts beside the test; empty if it does. */
        int ended = 0;             /**< Counts the started programs nobody waited for. */

    private:
        /// @brief Stands for a started program.
        class ScriptedProgram final : public SushiSYCL::Compiler::RunningProgram
        {
            public:
                /// @brief Takes the runner, which outlives it, and the command.
                ScriptedProgram(ScriptedRunner& runner, SushiSYCL::Compiler::Command command)
                    : runner_(runner), command_(std::move(command))
                {
                }

                ScriptedProgram(const ScriptedProgram&) = delete;
                ScriptedProgram& operator=(const ScriptedProgram&) = delete;
                ScriptedProgram(ScriptedProgram&&) = delete;
                ScriptedProgram& operator=(ScriptedProgram&&) = delete;

                ~ScriptedProgram() override
                {
                    runner_.ended += was_waited_for_ ? 0 : 1;
                }

                SushiSYCL::Compiler::ProcessOutcome wait() override
                {
                    was_waited_for_ = true;
                    return runner_.program_(command_);
                }

            private:
                ScriptedRunner& runner_;              /**< Answers the command. */
                SushiSYCL::Compiler::Command command_; /**< The command. */
                bool was_waited_for_ = false;         /**< Says whether it was answered. */
        };

        Program program_; /**< Answers every command. */
};

/// @brief Returns the argument after @p option, or an empty text without one.
inline std::string value_after(const SushiSYCL::Compiler::Command& command, std::string_view option)
{
    const auto found = std::ranges::find(command.arguments, option);
    const bool has_value =
        found != command.arguments.end() && std::next(found) != command.arguments.end();
    return has_value ? *std::next(found) : std::string{};
}

/// @brief Returns whether @p command has @p argument.
inline bool has_argument(const SushiSYCL::Compiler::Command& command, std::string_view argument)
{
    return std::ranges::contains(command.arguments, argument);
}

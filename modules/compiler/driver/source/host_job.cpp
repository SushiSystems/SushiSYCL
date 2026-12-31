/**************************************************************************/
/* host_job.cpp                                                           */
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
 * @file host_job.cpp
 * @brief Implements the split of a front-end job into language and code generation.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/host_job.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Lists options of host code that take the next argument as their value.
        constexpr std::array<std::string_view, 19> K_HOST_OPTIONS_WITH_VALUE{
            "-coverage-data-file",
            "-coverage-notes-file",
            "-diagnostic-log-file",
            "-header-include-file",
            "-mllvm",
            "-mrelocation-model",
            "-pic-level",
            "-serialize-diagnostic-file",
            "-split-dwarf-file",
            "-split-dwarf-output",
            "-stack-protector",
            "-stack-protector-buffer-size",
            "-stack-usage-file",
            "-target-abi",
            "-target-linker-version",
            "-tune-cpu",
            "-dwarf-debug-flags",
            "-mfloat-abi",
            "-msmall-data-limit",
        };

        /// @brief Lists options of host code that stand alone.
        constexpr std::array<std::string_view, 17> K_HOST_OPTIONS{
            "-faddrsig",
            "-fdata-sections",
            "-ffunction-sections",
            "-fmath-errno",
            "-fms-volatile",
            "-fsycl-is-host",
            "-gcodeview",
            "-gcodeview-command-line",
            "-gcodeview-ghash",
            "-gno-codeview-command-line",
            "-gno-column-info",
            "-mconstructor-aliases",
            "-mincremental-linker-compatible",
            "-mnoexecstack",
            "-pic-is-pie",
            "-vectorize-loops",
            "-vectorize-slp",
        };

        /// @brief Lists how groups of host options begin.
        constexpr std::array<std::string_view, 27> K_HOST_PREFIXES{
            "--dependent-lib=",
            "-O",
            "-debug-info-kind=",
            "-debugger-tuning=",
            "-dwarf-version=",
            "-exception-model=",
            "-fcf-protection",
            "-fcoverage-",
            "-ffp-contract=",
            "-finstrument-",
            "-flto",
            "-fno-sanitize",
            "-fopenmp",
            "-fpatchable-",
            "-fprofile-",
            "-fsanitize",
            "-fsplit-",
            "-fstack-",
            "-funwind-tables=",
            "-gkey-instructions",
            "-gsplit-dwarf",
            "-gz",
            "-mcmodel=",
            "-mframe-pointer=",
            "-mharden-",
            "-mstack-",
            "-object-file-name=",
        };

        /// @brief Holds an option that says what the job makes.
        struct ActionOption
        {
                std::string_view option; /**< The option of the job. */
                JobAction action;        /**< What the job then makes. */
        };

        /// @brief Makes the job write an object, with no later step that assembles or links code.
        constexpr std::string_view K_OBJECT_ACTION = "-emit-obj";

        /// @brief Lists the options that say what the job makes.
        constexpr std::array<ActionOption, 11> K_ACTIONS{{
            {K_OBJECT_ACTION, JobAction::Compile},
            {"-S", JobAction::Compile},
            {"-emit-llvm", JobAction::Compile},
            {"-emit-llvm-bc", JobAction::Compile},
            {"-fsyntax-only", JobAction::CheckSyntax},
            {"-emit-pch", JobAction::PrecompileHeader},
            {"-E", JobAction::Preprocess},
            {"-Eonly", JobAction::Preprocess},
            {"-M", JobAction::Preprocess},
            {"-MM", JobAction::Preprocess},
            {"-ast-dump", JobAction::Preprocess},
        }};

        /// @brief Returns whether a device pass leaves @p option to the host.
        bool is_host_option(std::string_view option)
        {
            return std::ranges::contains(K_HOST_OPTIONS, option) ||
                   std::ranges::any_of(K_HOST_PREFIXES,
                                       [option](std::string_view prefix)
                                       {
                                           return option.starts_with(prefix);
                                       });
        }

        /// @brief Returns where @p job keeps the value of @p option, or null for another option.
        std::string* value_of(HostJob& job, std::string_view option)
        {
            struct Fact
            {
                    std::string_view option;
                    std::string HostJob::* value;
            };
            constexpr std::array<Fact, 6> K_FACTS{{
                {"-triple", &HostJob::triple},
                {"-target-cpu", &HostJob::cpu},
                {"-include-pch", &HostJob::precompiled_header},
                {"-dependency-file", &HostJob::dependency_file},
                {"-o", &HostJob::output},
                {"-x", &HostJob::input_kind},
            }};
            const auto fact = std::ranges::find(K_FACTS, option, &Fact::option);
            return fact == K_FACTS.end() ? nullptr : &(job.*(fact->value));
        }

        /// @brief Stores what @p argument alone says about the job and returns whether it did.
        bool take_word(HostJob& job, const std::string& argument)
        {
            constexpr std::string_view K_CONTRACTION = "-ffp-contract=";
            constexpr std::string_view K_WRAPPING = "-fwrapv";
            const auto action = std::ranges::find(K_ACTIONS, argument, &ActionOption::option);
            if (action != K_ACTIONS.end())
            {
                job.action = action->action;
                job.writes_object = argument == K_OBJECT_ACTION;
                return true;
            }
            if (argument.starts_with(K_CONTRACTION))
            {
                job.contraction = argument.substr(K_CONTRACTION.size());
                return true;
            }
            if (argument == K_WRAPPING)
            {
                job.wraps_integers = true;
                return true;
            }
            return is_host_option(argument);
        }
    } // namespace

    HostJob parse_host_job(const std::vector<std::string>& arguments)
    {
        HostJob job;
        for (std::size_t index = 0; index < arguments.size(); ++index)
        {
            const std::string& argument = arguments[index];
            const bool has_next = index + 1 < arguments.size();
            if (std::string* const value = value_of(job, argument); value != nullptr && has_next)
            {
                *value = arguments[++index];
            }
            else if (argument == "-target-feature" && has_next)
            {
                job.cpu_features.push_back(arguments[++index]);
            }
            else if (std::ranges::contains(K_HOST_OPTIONS_WITH_VALUE, argument))
            {
                ++index;
            }
            else if (!has_next)
            {
                job.input = argument;
            }
            else if (!take_word(job, argument))
            {
                job.language_arguments.push_back(argument);
            }
        }
        return job;
    }
} // namespace SushiSYCL::Compiler

/**************************************************************************/
/* host_job.hpp                                                           */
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
 * @file host_job.hpp
 * @brief Declares what the driver learns from the front end's job for the host.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace SushiSYCL::Compiler
{
    /// @brief Names what a front-end job makes of its source.
    enum class JobAction : std::uint8_t
    {
        Compile,          /**< An object, or its assembly or LLVM code. */
        CheckSyntax,      /**< Nothing; the source is only checked. */
        PrecompileHeader, /**< A precompiled header. */
        Preprocess,       /**< Text or dependencies; no code is compiled. */
    };

    /// @brief Holds the host's job, split into what a device pass shares and what it replaces.
    struct HostJob
    {
            JobAction action = JobAction::Compile;       /**< Says what the job makes. */
            bool writes_object = false; /**< Says whether it makes machine code itself. */
            std::vector<std::string> language_arguments; /**< How the source is parsed: standard,
                                                            macros, include paths, warnings. */
            std::string triple;                          /**< Names the host's machine. */
            std::string cpu;                             /**< Names the host's processor. */
            std::vector<std::string> cpu_features; /**< The host's `-target-feature` values. */
            std::string contraction;        /**< The mode of `-ffp-contract`; empty without one. */
            bool wraps_integers = false;    /**< Says whether signed integers wrap (`-fwrapv`). */
            std::string precompiled_header; /**< The host's `-include-pch`; empty without one. */
            std::string dependency_file;    /**< Where dependencies are written; may be empty. */
            std::string output;             /**< Where the result goes; may be empty. */
            std::string input_kind;         /**< The value of `-x`. */
            std::string input;              /**< The source. */
    };

    /// @brief Splits the arguments of a front-end job, as `front_end_jobs` returns them.
    [[nodiscard]] HostJob parse_host_job(const std::vector<std::string>& arguments);
} // namespace SushiSYCL::Compiler

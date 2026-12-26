/**************************************************************************/
/* compile_driver.hpp                                                     */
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
 * @file compile_driver.hpp
 * @brief Declares the driver that turns one compile line into the passes of its targets.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <vector>

#include <SushiSYCL/driver/compile_outcome.hpp>

namespace SushiSYCL::Compiler
{
    class FileStore;
    class FrontEnd;
    class ProcessRunner;
    class TargetTable;
    struct LaunchLine;
    struct SyclOptions;

    /// @brief Runs the passes of a compile line that asks for SYCL and hands on any other line.
    class CompileDriver final
    {
        public:
            /**
             * @brief Takes the target table and what the driver reaches the system through.
             * @param targets The targets a line can name; it outlives the driver.
             * @param runner Starts the compilers; it outlives the driver.
             * @param files Holds what the compilers read and write; it outlives the driver.
             * @param device_headers The folder of the headers device passes read first, or empty.
             */
            CompileDriver(const TargetTable& targets, ProcessRunner& runner, FileStore& files,
                          std::string device_headers = {});

            CompileDriver(const CompileDriver&) = delete;
            CompileDriver& operator=(const CompileDriver&) = delete;
            CompileDriver(CompileDriver&&) = delete;
            CompileDriver& operator=(CompileDriver&&) = delete;
            ~CompileDriver() = default;

            /**
             * @brief Compiles as @p arguments say, or prints the targets a list stands for.
             * @param arguments The arguments of `sushisycl++`.
             * @param default_front_end The clang++ of a line that names none; empty for none.
             */
            [[nodiscard]] CompileOutcome run(const std::vector<std::string>& arguments,
                                             const std::string& default_front_end) const;

        private:
            /// @brief Returns the names @p names stand for, one per line.
            [[nodiscard]] CompileOutcome
            expand_targets(const std::vector<std::string>& names) const;

            /// @brief Compiles a line whose @p options ask for SYCL.
            [[nodiscard]] CompileOutcome compile_sycl(const LaunchLine& line,
                                                      const FrontEnd& front_end,
                                                      const SyclOptions& options) const;

            const TargetTable& targets_; /**< The targets a line can name. */
            ProcessRunner& runner_;      /**< Starts the compilers. */
            FileStore& files_;           /**< Holds the files of a compile. */
            std::string device_headers_; /**< The headers device passes read first. */
    };
} // namespace SushiSYCL::Compiler

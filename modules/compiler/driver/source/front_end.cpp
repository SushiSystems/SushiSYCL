/**************************************************************************/
/* front_end.cpp                                                          */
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
 * @file front_end.cpp
 * @brief Defines the command lines of the clang++ that compiles SYCL sources.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/front_end.hpp>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <string_view>
#include <utility>

#include <SushiSYCL/driver/host_job.hpp>
#include <SushiSYCL/driver/temporary_files.hpp>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Puts @p more behind the words of @p line.
        void append(std::vector<std::string>& line, const std::vector<std::string>& more)
        {
            line.insert(line.end(), more.begin(), more.end());
        }

        /// @brief Returns what @p options adds to the user's own arguments.
        std::vector<std::string> added_arguments(const HostPassOptions& options)
        {
            std::vector<std::string> added;
            for (const std::string& macro : options.macros)
            {
                added.push_back("-D" + macro);
            }
            if (options.has_device_pass)
            {
                // The device pass honours an attribute the host pass ignores, so the layouts differ.
                added.emplace_back("-Werror=ignored-attributes");
                added.emplace_back("-fpch-instantiate-templates");
            }
            if (!options.integration_header.empty())
            {
                added.insert(added.end(), {"-include", options.integration_header});
            }
            return added;
        }
    } // namespace

    FrontEnd::FrontEnd(std::string program, std::string device_headers)
        : program_(std::move(program)), device_headers_(std::move(device_headers))
    {
    }

    const std::string& FrontEnd::program() const noexcept
    {
        return program_;
    }

    bool FrontEnd::takes_msvc_options() const
    {
        const std::size_t separator = program_.find_last_of("/\\");
        std::string_view name = program_;
        name.remove_prefix(separator == std::string::npos ? 0 : separator + 1);
        const std::string_view stem = name.substr(0, name.rfind('.'));
        return stem == "cl" || stem == "clang-cl";
    }

    Command FrontEnd::job_query(const std::vector<std::string>& arguments) const
    {
        Command command{program_, {"-###"}, true};
        // Kept temporary files split a compile into one job per stage.
        std::ranges::copy_if(arguments, std::back_inserter(command.arguments),
                             [](const std::string& argument)
                             {
                                 return !keeps_temporary_files(argument);
                             });
        return command;
    }

    Command FrontEnd::device_pass(const HostJob& job, const DevicePassOptions& options) const
    {
        Command command{program_, {"-cc1", "-fsycl-is-device", "-aux-triple", job.triple}, true};
        std::vector<std::string>& line = command.arguments;
        if (!job.cpu.empty())
        {
            line.insert(line.end(), {"-aux-target-cpu", job.cpu});
        }
        for (const std::string& feature : job.cpu_features)
        {
            line.insert(line.end(), {"-aux-target-feature", feature});
        }
        append(line, options.target_arguments);
        line.push_back("-ffp-contract=" + options.arithmetic.contraction);
        if (!options.arithmetic.overflow.empty())
        {
            line.push_back(options.arithmetic.overflow);
        }
        // Calls of the C library's math functions stay calls, and the device library answers them.
        line.insert(line.end(),
                    {"-fmath-errno", "-fno-builtin-lround", "-fno-builtin-lroundf"});
        if (!device_headers_.empty())
        {
            line.insert(line.end(), {"-internal-isystem", device_headers_});
        }
        append(line, job.language_arguments);
        if (!options.dependency_file.empty())
        {
            line.insert(line.end(), {"-dependency-file", options.dependency_file});
        }
        if (!options.precompiled_header.empty())
        {
            line.insert(line.end(), {"-include-pch", options.precompiled_header});
        }
        if (job.action == JobAction::PrecompileHeader || !options.precompiled_header.empty())
        {
            line.emplace_back("-fpch-instantiate-templates");
        }
        switch (job.action)
        {
            case JobAction::CheckSyntax: line.emplace_back("-fsyntax-only"); break;
            case JobAction::PrecompileHeader: line.emplace_back("-emit-pch"); break;
            case JobAction::Compile: line.push_back(options.output_action); break;
            case JobAction::Preprocess: break;
        }
        if (!options.output.empty())
        {
            line.insert(line.end(), {"-o", options.output});
        }
        line.insert(line.end(), {"-x", job.input_kind, job.input});
        return command;
    }

    Command FrontEnd::host_pass(const std::vector<std::string>& arguments,
                                const HostPassOptions& options) const
    {
        Command command{program_, {"-Xclang", "-fsycl-is-host"}, true};
        append(command.arguments, added_arguments(options));
        append(command.arguments, arguments);
        return command;
    }

    Command FrontEnd::host_job(const std::vector<std::string>& job, const std::string& output,
                               const HostPassOptions& options) const
    {
        Command command{program_, {"-cc1", "-fsycl-is-host"}, true};
        std::vector<std::string>& line = command.arguments;
        append(line, added_arguments(options));
        append(line, job);
        const auto option = std::ranges::find(line, "-o");
        if (option != line.end() && std::next(option) != line.end())
        {
            *std::next(option) = output;
        }
        return command;
    }
} // namespace SushiSYCL::Compiler

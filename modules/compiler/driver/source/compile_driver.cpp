/**************************************************************************/
/* compile_driver.cpp                                                     */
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
 * @file compile_driver.cpp
 * @brief Defines the driver that turns one compile line into the passes of its targets.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/compile_driver.hpp>

#include <algorithm>
#include <initializer_list>
#include <utility>

#include <SushiSYCL/driver/device_pipeline.hpp>
#include <SushiSYCL/driver/device_target.hpp>
#include <SushiSYCL/driver/file_store.hpp>
#include <SushiSYCL/driver/front_end.hpp>
#include <SushiSYCL/driver/launch_line.hpp>
#include <SushiSYCL/driver/process_runner.hpp>
#include <SushiSYCL/driver/response_file.hpp>
#include <SushiSYCL/driver/sycl_options.hpp>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns the outcome of a line no compiler was started for.
        CompileOutcome refuse(std::string problem)
        {
            return {1, std::move(problem), {}};
        }

        /// @brief Runs @p command and returns its exit code, or why it did not start.
        CompileOutcome run_command(ProcessRunner& runner, const Command& command)
        {
            const ProcessOutcome outcome = runner.run(command);
            if (!outcome.problem.empty())
            {
                return refuse("cannot start '" + command.program + "': " + outcome.problem);
            }
            return {outcome.exit_code, {}, {}};
        }

        /// @brief Returns the user's own compile behind the words of its launcher, if it has one.
        Command passthrough_command(const LaunchLine& line, const std::string& compiler)
        {
            std::vector<std::string> words = line.passthrough_launcher;
            words.push_back(compiler);
            words.insert(words.end(), line.arguments.begin(), line.arguments.end());
            Command command{words.front(), {}, line.passthrough_launcher.empty()};
            command.arguments.assign(words.begin() + 1, words.end());
            return command;
        }

        /// @brief Returns the first of @p names that is not empty, or an empty name.
        std::string first_named(std::initializer_list<std::string> names)
        {
            const auto name = std::ranges::find_if(names,
                                                   [](const std::string& candidate)
                                                   {
                                                       return !candidate.empty();
                                                   });
            return name == names.end() ? std::string{} : *name;
        }
    } // namespace

    CompileDriver::CompileDriver(std::vector<const DeviceTarget*> targets, ProcessRunner& runner,
                                 FileStore& files, std::string device_headers)
        : targets_(std::move(targets)),
          runner_(runner),
          files_(files),
          device_headers_(std::move(device_headers))
    {
    }

    CompileOutcome CompileDriver::run(const std::vector<std::string>& arguments,
                                      const std::string& default_front_end) const
    {
        const LaunchLine line = parse_launch_line(arguments);
        if (!line.problem.empty())
        {
            return refuse(line.problem);
        }
        const FrontEnd front_end(first_named({line.front_end, line.compiler, default_front_end}),
                                 device_headers_);
        if (front_end.program().empty())
        {
            return refuse("no front end; name a clang++ with --front-end or SY_FRONT_END");
        }

        const ExpandedArguments expanded = expand_response_files(line.arguments,
                                                                 [this](const std::string& path)
                                                                 {
                                                                     return files_.read(path);
                                                                 });
        if (!expanded.problem.empty())
        {
            return refuse(expanded.problem);
        }
        const SyclOptions options = parse_sycl_options(expanded.arguments);
        if (!options.enabled)
        {
            return run_command(
                runner_,
                passthrough_command(line, first_named({line.compiler, front_end.program()})));
        }
        return compile_sycl(line, front_end, options);
    }

    CompileOutcome CompileDriver::compile_sycl(const LaunchLine& line, const FrontEnd& front_end,
                                               const SyclOptions& options) const
    {
        if (front_end.takes_msvc_options() || FrontEnd(line.compiler).takes_msvc_options())
        {
            return refuse("SYCL sources need clang++ and its GNU-style options; cl and clang-cl "
                          "take MSVC's");
        }
        if (!options.unknown_option.empty())
        {
            return refuse("unknown SYCL option '" + options.unknown_option + "'");
        }
        const ResolvedTargets targets = resolve_targets(options.targets);
        if (!targets.problem.empty())
        {
            return refuse(targets.problem);
        }
        std::vector<std::string> macros;
        bool has_device_pass = false;
        for (const LineTarget& target : targets.targets)
        {
            const std::vector<std::string> more = target.target->host_pass_macros();
            macros.insert(macros.end(), more.begin(), more.end());
            has_device_pass = has_device_pass || target.target->device_compiler() != nullptr;
        }
        if (has_device_pass)
        {
            return DevicePipeline(front_end, runner_, files_)
                .compile(options.other_arguments, targets.targets, macros,
                         options.has_device_line_tables);
        }
        return run_command(runner_,
                           front_end.host_pass(options.other_arguments, {macros, {}, false}));
    }

    CompileDriver::ResolvedTargets
    CompileDriver::resolve_targets(const std::vector<std::string>& names) const
    {
        ResolvedTargets resolved;
        if (names.empty())
        {
            resolved.problem =
                "-fsycl names no target; add -fsycl-targets= with one of: " + supported_targets();
        }
        for (const std::string& name : names)
        {
            const auto target = std::ranges::find_if(targets_,
                                                     [&name](const DeviceTarget* candidate)
                                                     {
                                                         return candidate->claims(name);
                                                     });
            if (target == targets_.end())
            {
                resolved.problem =
                    "unknown target '" + name + "'; the targets are: " + supported_targets();
                break;
            }
            resolved.targets.push_back({name, *target});
        }
        return resolved;
    }

    std::string CompileDriver::supported_targets() const
    {
        std::string list;
        for (const DeviceTarget* const target : targets_)
        {
            list += list.empty() ? "" : ", ";
            list += target->spelling();
        }
        return list;
    }
} // namespace SushiSYCL::Compiler

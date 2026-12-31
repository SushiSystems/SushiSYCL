/**************************************************************************/
/* device_pipeline.cpp                                                    */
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
 * @file device_pipeline.cpp
 * @brief Implements the passes of a source that has device targets.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/device_pipeline.hpp>

#include <algorithm>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/device_image/image_writer.hpp>
#include <SushiSYCL/driver/dependency_file.hpp>
#include <SushiSYCL/driver/device_compiler.hpp>
#include <SushiSYCL/driver/device_target.hpp>
#include <SushiSYCL/driver/file_store.hpp>
#include <SushiSYCL/driver/front_end.hpp>
#include <SushiSYCL/driver/front_end_jobs.hpp>
#include <SushiSYCL/driver/host_job.hpp>
#include <SushiSYCL/driver/integration_header.hpp>
#include <SushiSYCL/driver/object_host_pass.hpp>
#include <SushiSYCL/driver/process_runner.hpp>
#include <SushiSYCL/driver/temporary_files.hpp>

namespace SushiSYCL::Compiler
{
    /// @brief Holds the code of a target under the name the line gave it.
    struct DevicePipeline::CompiledTarget
    {
            std::string name; /**< Names the target. */
            DeviceCode code;  /**< Holds its kernels and their code. */
    };

    namespace
    {
        constexpr std::string_view K_IMAGE_NAME = "device.image";
        constexpr std::string_view K_HEADER_NAME = "integration.hpp";

        /// @brief Returns why the device code of a line fits in no image.
        std::string image_problem(DeviceImage::ImageWriteStatus status)
        {
            switch (status)
            {
                case DeviceImage::ImageWriteStatus::DuplicateName:
                    return "the line names a target twice";
                case DeviceImage::ImageWriteStatus::TooLarge:
                    return "the device code of the source is over 4 GiB";
                case DeviceImage::ImageWriteStatus::EmptyName:
                    return "the device code has a kernel without a name";
                case DeviceImage::ImageWriteStatus::Ok: break;
            }
            return {};
        }

        /// @brief Returns whether @p arguments say how to fuse multiplies and adds.
        bool names_contraction(const std::vector<std::string>& arguments)
        {
            return std::ranges::any_of(arguments,
                                       [](std::string_view argument)
                                       {
                                           return argument.starts_with("-ffp-contract=") ||
                                                  argument.starts_with("-ffp-model=") ||
                                                  argument == "-ffast-math";
                                       });
        }

        /// @brief Returns whether @p arguments ask for signed integers that wrap.
        bool names_wrapping(const std::vector<std::string>& arguments)
        {
            return std::ranges::any_of(arguments,
                                       [](std::string_view argument)
                                       {
                                           return argument == "-fwrapv" ||
                                                  argument == "-fno-strict-overflow";
                                       });
        }

        /// @brief Returns how the devices compute for a line of @p arguments whose host job is @p job.
        DeviceArithmetic arithmetic_of(const std::vector<std::string>& arguments,
                                       const HostJob& job)
        {
            DeviceArithmetic arithmetic;
            arithmetic.contraction = names_contraction(arguments) ? job.contraction : "fast";
            if (job.wraps_integers)
            {
                // `-fms-compatibility` alone makes them wrap, so the pass needs the option's opposite.
                arithmetic.overflow = names_wrapping(arguments) ? "-fwrapv" : "-fno-wrapv";
            }
            return arithmetic;
        }

        /// @brief Returns what the pass of @p target needs beside the line, without its files.
        DevicePassOptions pass_options_of(const PassOptions& pass, const HostJob& job,
                                          const DeviceArithmetic& arithmetic,
                                          const LineTarget& target)
        {
            DevicePassOptions options;
            options.target_arguments = pass.arguments;
            options.output_action = pass.output_action;
            options.arithmetic = arithmetic;
            if (!job.precompiled_header.empty())
            {
                options.precompiled_header = job.precompiled_header + "." + target.name;
            }
            return options;
        }

        /// @brief Returns the name of the file that lists what the pass of @p target read.
        std::string dependency_name(const LineTarget& target)
        {
            return target.name + ".d";
        }

        /// @brief Returns whether clang's driver itself writes a file for @p argument.
        bool needs_clangs_driver(std::string_view argument)
        {
            return keeps_temporary_files(argument) || argument.starts_with("-MJ") ||
                   argument.starts_with("-fproc-stat-report");
        }

        /// @brief Returns whether @p job writes its dependencies to a file.
        bool writes_dependencies(const HostJob& job)
        {
            return !job.dependency_file.empty() && job.dependency_file != "-";
        }
    } // namespace

    DevicePipeline::DevicePipeline(const FrontEnd& front_end, ProcessRunner& runner,
                                   FileStore& files) noexcept
        : front_end_(front_end), runner_(runner), files_(files)
    {
    }

    CompileOutcome DevicePipeline::compile(const std::vector<std::string>& arguments,
                                           const std::vector<LineTarget>& targets,
                                           const std::vector<std::string>& macros,
                                           bool has_line_tables) const
    {
        const HostPassOptions host{macros, {}, true};
        const Command query = front_end_.job_query(arguments);
        const CapturedRun printed = runner_.capture(query);
        if (!printed.outcome.problem.empty())
        {
            return refuse("cannot start '" + query.program + "': " + printed.outcome.problem);
        }
        const std::vector<std::vector<std::string>> jobs = front_end_jobs(printed.errors);
        // The host pass repeats clang's own message for a line clang refuses.
        if (printed.outcome.exit_code != 0 || jobs.empty())
        {
            return run(front_end_.host_pass(arguments, host));
        }
        if (jobs.size() > 1)
        {
            return refuse(
                "the line compiles several sources; with a GPU target each source needs a "
                "line of its own");
        }

        const HostJob job = parse_host_job(jobs.front());
        const DeviceArithmetic arithmetic = arithmetic_of(arguments, job);
        const Line line{arguments, targets, jobs.front(), job, arithmetic, has_line_tables};
        switch (job.action)
        {
            case JobAction::Compile: return compile_object(line, host);
            case JobAction::CheckSyntax:
            case JobAction::PrecompileHeader: return compile_without_object(line, host);
            case JobAction::Preprocess: break;
        }
        return run(front_end_.host_pass(arguments, host));
    }

    CompileOutcome DevicePipeline::compile_without_object(const Line& line,
                                                          const HostPassOptions& host) const
    {
        std::optional<TemporaryFiles> folder;
        if (writes_dependencies(line.job))
        {
            folder.emplace(files_,
                           line.job.output.empty() ? line.job.dependency_file : line.job.output,
                           std::ranges::any_of(line.arguments, keeps_temporary_files));
            if (!folder->is_ready())
            {
                return refuse("cannot create the folder '" + folder->folder() + "'");
            }
        }
        for (const LineTarget& target : line.targets)
        {
            const DeviceCompiler* const compiler = target.target->device_compiler();
            if (compiler == nullptr)
            {
                continue;
            }
            const PassOptions pass = compiler->pass_options(target.name, line.has_line_tables);
            DevicePassOptions options = pass_options_of(pass, line.job, line.arithmetic, target);
            if (line.job.action == JobAction::PrecompileHeader)
            {
                options.output = line.job.output + "." + target.name;
            }
            if (folder)
            {
                options.dependency_file = folder->path_of(dependency_name(target));
            }
            CompileOutcome outcome = run(front_end_.device_pass(line.job, options));
            if (outcome.is_stopped())
            {
                return outcome;
            }
        }
        CompileOutcome outcome = run(front_end_.host_pass(line.arguments, host));
        if (folder && !outcome.is_stopped())
        {
            std::string problem = merge_dependency_files(line, *folder);
            return problem.empty() ? outcome : refuse(std::move(problem));
        }
        return outcome;
    }

    bool DevicePipeline::is_one_job(const Line& line)
    {
        return line.job.writes_object && std::ranges::contains(line.arguments, "-c") &&
               std::ranges::none_of(line.arguments, needs_clangs_driver);
    }

    CompileOutcome DevicePipeline::compile_object(const Line& line,
                                                  const HostPassOptions& host) const
    {
        const TemporaryFiles folder(files_, line.job.output,
                                    std::ranges::any_of(line.arguments, keeps_temporary_files));
        if (!folder.is_ready())
        {
            return refuse("cannot create the folder '" + folder.folder() + "'");
        }
        if (const std::string problem = missing_tools(line); !problem.empty())
        {
            return refuse(problem);
        }

        std::optional<ObjectHostPass> host_pass;
        if (is_one_job(line))
        {
            host_pass.emplace(front_end_, runner_, files_, folder);
            CompileOutcome started = host_pass->start(line.job_arguments, host);
            if (started.is_stopped())
            {
                return started;
            }
        }
        std::vector<CompiledTarget> compiled;
        for (const LineTarget& target : line.targets)
        {
            CompileOutcome outcome = compile_target(line, target, folder, compiled);
            if (outcome.is_stopped())
            {
                return outcome;
            }
        }
        const DeviceImage::ImageWriteResult image = write_image_of(compiled);
        if (image.status != DeviceImage::ImageWriteStatus::Ok)
        {
            return refuse(image_problem(image.status));
        }
        const std::string_view bytes(reinterpret_cast<const char*>(image.bytes.data()),
                                     image.bytes.size());

        CompileOutcome outcome = host_pass ? host_pass->finish(bytes, line.job.output)
                                           : run_host_pass(line, folder, host, bytes);
        if (!outcome.is_stopped() && writes_dependencies(line.job))
        {
            outcome.problem = merge_dependency_files(line, folder);
            outcome.exit_code = outcome.problem.empty() ? 0 : 1;
        }
        if (!outcome.is_stopped() && compiled.empty())
        {
            outcome.note = "'" + line.job.input +
                           "' holds no kernel; compiled without -fsycl it needs no device pass";
        }
        return outcome;
    }

    std::string DevicePipeline::missing_tools(const Line& line)
    {
        for (const LineTarget& target : line.targets)
        {
            if (const DeviceCompiler* const compiler = target.target->device_compiler())
            {
                PassOptions pass = compiler->pass_options(target.name, line.has_line_tables);
                if (!pass.problem.empty())
                {
                    return std::move(pass.problem);
                }
            }
        }
        return {};
    }

    CompileOutcome DevicePipeline::compile_target(const Line& line, const LineTarget& target,
                                                  const TemporaryFiles& folder,
                                                  std::vector<CompiledTarget>& compiled) const
    {
        const DeviceCompiler* const compiler = target.target->device_compiler();
        if (compiler == nullptr)
        {
            return {};
        }
        const PassOptions pass = compiler->pass_options(target.name, line.has_line_tables);
        DevicePassOptions options = pass_options_of(pass, line.job, line.arithmetic, target);
        options.output = folder.path_of(target.name + pass.output_suffix);
        if (writes_dependencies(line.job))
        {
            options.dependency_file = folder.path_of(dependency_name(target));
        }
        CompileOutcome outcome = run(front_end_.device_pass(line.job, options));
        if (outcome.is_stopped())
        {
            return outcome;
        }
        DeviceCode code = compiler->finish(
            {target.name, front_end_.program(), options.output, line.has_line_tables}, runner_,
            files_);
        if (!code.problem.empty())
        {
            return refuse(std::move(code.problem));
        }
        outcome.exit_code = code.exit_code;
        if (!code.kernel_names.empty())
        {
            compiled.push_back({target.name, std::move(code)});
        }
        return outcome;
    }

    DeviceImage::ImageWriteResult
    DevicePipeline::write_image_of(const std::vector<CompiledTarget>& compiled)
    {
        if (compiled.empty())
        {
            return {};
        }
        DeviceImage::Image image;
        for (const CompiledTarget& target : compiled)
        {
            DeviceImage::ImageTarget record;
            record.name = target.name;
            record.kernel_names.assign(target.code.kernel_names.begin(),
                                       target.code.kernel_names.end());
            for (const CodeBlock& block : target.code.blocks)
            {
                record.payloads.push_back({block.kind, std::as_bytes(std::span(block.bytes))});
            }
            image.targets.push_back(std::move(record));
        }
        return DeviceImage::write_image(std::move(image));
    }

    CompileOutcome DevicePipeline::run_host_pass(const Line& line, const TemporaryFiles& folder,
                                                 HostPassOptions host,
                                                 std::string_view image) const
    {
        if (!image.empty())
        {
            const std::string image_path = folder.path_of(K_IMAGE_NAME);
            host.integration_header = folder.path_of(K_HEADER_NAME);
            const std::string text = line.job.writes_object
                                         ? assembled_image_header(image_path, image.size())
                                         : embedded_image_header(K_IMAGE_NAME);
            if (!files_.write(image_path, std::string(image)) ||
                !files_.write(host.integration_header, text))
            {
                return refuse("cannot write the device image to '" + folder.folder() + "'");
            }
        }
        return run(front_end_.host_pass(line.arguments, host));
    }

    std::string DevicePipeline::merge_dependency_files(const Line& line,
                                                          const TemporaryFiles& folder) const
    {
        const std::optional<std::string> host = files_.read(line.job.dependency_file);
        std::vector<std::string> devices;
        for (const LineTarget& target : line.targets)
        {
            if (target.target->device_compiler() != nullptr)
            {
                devices.push_back(
                    files_.read(folder.path_of(dependency_name(target))).value_or(std::string{}));
            }
        }
        if (!host || !files_.write(line.job.dependency_file,
                                   merge_dependencies(*host, devices, ".sushisycl")))
        {
            return "cannot rewrite the dependency file '" + line.job.dependency_file + "'";
        }
        return {};
    }

    CompileOutcome DevicePipeline::run(const Command& command) const
    {
        const ProcessOutcome outcome = runner_.run(command);
        if (!outcome.problem.empty())
        {
            return refuse("cannot start '" + command.program + "': " + outcome.problem);
        }
        return {outcome.exit_code, {}, {}, {}, {}};
    }
} // namespace SushiSYCL::Compiler

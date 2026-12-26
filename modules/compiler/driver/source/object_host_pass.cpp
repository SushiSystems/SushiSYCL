/**************************************************************************/
/* object_host_pass.cpp                                                   */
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
 * @file object_host_pass.cpp
 * @brief Implements the host pass of an object that runs beside the device passes.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/object_host_pass.hpp>

#include <cstddef>
#include <optional>
#include <utility>

#include <SushiSYCL/driver/file_store.hpp>
#include <SushiSYCL/driver/front_end.hpp>
#include <SushiSYCL/driver/integration_header.hpp>
#include <SushiSYCL/driver/object_section.hpp>
#include <SushiSYCL/driver/process_runner.hpp>
#include <SushiSYCL/driver/temporary_files.hpp>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::string_view K_HEADER_NAME = "integration.hpp";
        constexpr std::string_view K_OBJECT_NAME = "host.o";
        constexpr std::string_view K_MESSAGES_NAME = "host.txt";

        /// @brief Returns why a section did not get its contents, or an empty text.
        std::string fill_problem(SectionFillStatus status)
        {
            switch (status)
            {
                case SectionFillStatus::UnknownFormat:
                    return "the host pass wrote no ELF or COFF object of 64 bits";
                case SectionFillStatus::NoSection:
                    return "the host pass left no place for the device image";
                case SectionFillStatus::TooLarge:
                    return "the object is over 4 GiB with its device image";
                case SectionFillStatus::Ok: break;
            }
            return {};
        }

        /// @brief Returns @p text with each line ended by `\n` alone, as a text stream takes it.
        std::string plain_lines(std::string_view text)
        {
            std::string plain;
            plain.reserve(text.size());
            for (std::size_t at = 0; at < text.size(); ++at)
            {
                if (text.substr(at, 2) != "\r\n")
                {
                    plain.push_back(text[at]);
                }
            }
            return plain;
        }
    } // namespace

    ObjectHostPass::ObjectHostPass(const FrontEnd& front_end, ProcessRunner& runner,
                                   FileStore& files, const TemporaryFiles& folder) noexcept
        : front_end_(front_end), runner_(runner), files_(files), folder_(folder)
    {
    }

    ObjectHostPass::~ObjectHostPass() = default;

    CompileOutcome ObjectHostPass::start(const std::vector<std::string>& job,
                                         HostPassOptions options)
    {
        options.integration_header = folder_.path_of(K_HEADER_NAME);
        if (!files_.write(options.integration_header, reserved_image_header()))
        {
            return refuse("cannot write to the folder '" + folder_.folder() + "'");
        }
        const Command command = front_end_.host_job(job, folder_.path_of(K_OBJECT_NAME), options);
        StartedRun started =
            runner_.start(command, files_.path_for_tools(folder_.path_of(K_MESSAGES_NAME)));
        if (started.program == nullptr)
        {
            return refuse("cannot start '" + command.program + "': " + started.problem);
        }
        program_ = std::move(started.program);
        return {};
    }

    CompileOutcome ObjectHostPass::finish(std::string_view image, const std::string& object)
    {
        const ProcessOutcome ended = program_->wait();
        program_.reset();
        CompileOutcome outcome{ended.exit_code, ended.problem, {}, {}, {}};
        outcome.messages =
            plain_lines(files_.read(folder_.path_of(K_MESSAGES_NAME)).value_or(""));
        if (outcome.is_stopped())
        {
            return outcome;
        }
        outcome.problem = image.empty() ? "" : place(image);
        if (outcome.problem.empty() && !files_.move(folder_.path_of(K_OBJECT_NAME), object))
        {
            outcome.problem = "cannot write the object '" + object + "'";
        }
        outcome.exit_code = outcome.problem.empty() ? 0 : 1;
        return outcome;
    }

    std::string ObjectHostPass::place(std::string_view image)
    {
        const std::string path = folder_.path_of(K_OBJECT_NAME);
        std::optional<std::string> object = files_.read(path);
        if (!object)
        {
            return "cannot read '" + path + "', which holds the host's code";
        }
        std::string problem =
            fill_problem(fill_section(*object, K_IMAGE_SECTION, image_section(image)));
        if (problem.empty() && !files_.write(path, *object))
        {
            problem = "cannot write the device image to '" + path + "'";
        }
        return problem;
    }
} // namespace SushiSYCL::Compiler

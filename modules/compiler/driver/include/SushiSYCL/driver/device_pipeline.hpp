/**************************************************************************/
/* device_pipeline.hpp                                                    */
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
 * @file device_pipeline.hpp
 * @brief Declares the compile of a source for devices that have a pass of their own.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/device_image/image_writer.hpp>
#include <SushiSYCL/driver/compile_outcome.hpp>

namespace SushiSYCL::Compiler
{
    class DeviceTarget;
    class FileStore;
    class FrontEnd;
    class ProcessRunner;
    class TemporaryFiles;
    struct Command;
    struct HostJob;
    struct HostPassOptions;

    /// @brief Holds a target under the name the compile line gave it.
    struct LineTarget
    {
            std::string name;           /**< The name on the line, such as `nvidia_gpu_sm_86`. */
            const DeviceTarget* target; /**< The target that claims the name. */
    };

    /// @brief Runs a pass per device and the host pass, and puts what the devices got into the
    /// host's output.
    class DevicePipeline final
    {
        public:
            /// @brief Takes what the passes run through; all three outlive the pipeline.
            DevicePipeline(const FrontEnd& front_end, ProcessRunner& runner,
                           FileStore& files) noexcept;

            /**
             * @brief Compiles the source of a line for @p targets.
             * @param arguments The user's line without its SYCL options.
             * @param macros The macros of the targets, for the host pass.
             * @param has_line_tables Whether the device code maps to lines of the source.
             */
            [[nodiscard]] CompileOutcome compile(const std::vector<std::string>& arguments,
                                                 const std::vector<LineTarget>& targets,
                                                 const std::vector<std::string>& macros,
                                                 bool has_line_tables) const;

        private:
            struct CompiledTarget;

            /// @brief Holds the line of one compile and what was read from it.
            struct Line
            {
                    const std::vector<std::string>& arguments; /**< The user's line. */
                    const std::vector<LineTarget>& targets;    /**< The targets it names. */
                    const std::vector<std::string>& job_arguments; /**< The host's job. */
                    const HostJob& job; /**< The host's job, split into its parts. */
                    std::string contraction; /**< The mode of `-ffp-contract` on the devices. */
                    bool has_line_tables;    /**< Says whether device code maps to its source. */
            };

            /// @brief Runs the device passes of a line that makes no object, then its host pass.
            [[nodiscard]] CompileOutcome compile_without_object(const Line& line,
                                                                const HostPassOptions& host) const;

            /// @brief Compiles a source to an object that holds its device code.
            [[nodiscard]] CompileOutcome compile_object(const Line& line,
                                                        const HostPassOptions& host) const;

            /// @brief Returns whether the host's job alone makes all the line asks for, so that it
            /// can run beside the device passes.
            [[nodiscard]] static bool is_one_job(const Line& line);

            /// @brief Returns why a target of the line has no device pass, or an empty text.
            [[nodiscard]] static std::string missing_tools(const Line& line);

            /// @brief Runs the pass and the tools of @p target, if it has any, and adds its code to
            /// @p compiled when that holds a kernel.
            [[nodiscard]] CompileOutcome compile_target(const Line& line, const LineTarget& target,
                                                        const TemporaryFiles& folder,
                                                        std::vector<CompiledTarget>& compiled) const;

            /// @brief Returns the image of @p compiled, which has no bytes without a kernel.
            [[nodiscard]] static DeviceImage::ImageWriteResult
            write_image_of(const std::vector<CompiledTarget>& compiled);

            /// @brief Runs the user's own line as the host pass, which puts @p image into its output.
            [[nodiscard]] CompileOutcome run_host_pass(const Line& line,
                                                       const TemporaryFiles& folder,
                                                       HostPassOptions host,
                                                       std::string_view image) const;

            /// @brief Adds the files the device passes read to the line's dependency file and returns
            /// why it could not.
            [[nodiscard]] std::string merge_dependency_files(const Line& line,
                                                             const TemporaryFiles& folder) const;

            /// @brief Runs @p command and returns its exit code, or why it did not start.
            [[nodiscard]] CompileOutcome run(const Command& command) const;

            const FrontEnd& front_end_; /**< Writes the lines of the passes. */
            ProcessRunner& runner_;     /**< Starts the compilers. */
            FileStore& files_;          /**< Holds what the passes leave for each other. */
    };
} // namespace SushiSYCL::Compiler

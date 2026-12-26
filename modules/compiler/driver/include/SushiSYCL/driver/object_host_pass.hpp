/**************************************************************************/
/* object_host_pass.hpp                                                   */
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
 * @file object_host_pass.hpp
 * @brief Declares the host pass of an object that runs beside the device passes.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/driver/compile_outcome.hpp>

namespace SushiSYCL::Compiler
{
    class FileStore;
    class FrontEnd;
    class ProcessRunner;
    class RunningProgram;
    class TemporaryFiles;
    struct HostPassOptions;

    /**
     * @brief Compiles the host half of a source before its device image is known.
     *
     * The object waits in the folder of the compile and gets the image when both halves are there. A
     * pass nobody finished is ended with this object.
     */
    class ObjectHostPass final
    {
        public:
            /// @brief Takes what the pass runs through; all four outlive it.
            ObjectHostPass(const FrontEnd& front_end, ProcessRunner& runner, FileStore& files,
                           const TemporaryFiles& folder) noexcept;

            ObjectHostPass(const ObjectHostPass&) = delete;
            ObjectHostPass& operator=(const ObjectHostPass&) = delete;
            ObjectHostPass(ObjectHostPass&&) = delete;
            ObjectHostPass& operator=(ObjectHostPass&&) = delete;
            ~ObjectHostPass();

            /**
             * @brief Starts the pass and returns while it runs.
             * @param job The arguments of the host's job, as `front_end_jobs` returns them.
             */
            [[nodiscard]] CompileOutcome start(const std::vector<std::string>& job,
                                               HostPassOptions options);

            /**
             * @brief Waits for the pass and puts its object at @p object.
             * @param image The device image of the source; empty for a source without a kernel.
             * @pre `start` was called and did not stop the line.
             */
            [[nodiscard]] CompileOutcome finish(std::string_view image, const std::string& object);

        private:
            /// @brief Puts @p image into the object of the pass and returns why it could not.
            [[nodiscard]] std::string place(std::string_view image);

            const FrontEnd& front_end_;    /**< Writes the line of the pass. */
            ProcessRunner& runner_;        /**< Starts it. */
            FileStore& files_;             /**< Holds its files. */
            const TemporaryFiles& folder_; /**< Names them. */
            std::unique_ptr<RunningProgram> program_; /**< Is null while no pass runs. */
    };
} // namespace SushiSYCL::Compiler

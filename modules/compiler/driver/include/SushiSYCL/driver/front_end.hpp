/**************************************************************************/
/* front_end.hpp                                                          */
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
 * @file front_end.hpp
 * @brief Declares the clang++ that compiles SYCL sources.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <vector>

#include <SushiSYCL/driver/process_runner.hpp>

namespace SushiSYCL::Compiler
{
    struct HostJob;

    /// @brief Holds what the host pass of a line gets beside the user's arguments.
    struct HostPassOptions
    {
            std::vector<std::string> macros; /**< The macros the line's targets define. */
            std::string integration_header;  /**< The header to include first; may be empty. */
            bool has_device_pass = false;    /**< Says whether device passes read the source too. */
    };

    /// @brief Says how a device pass evaluates arithmetic.
    struct DeviceArithmetic
    {
            std::string contraction; /**< The mode of `-ffp-contract`. */
            std::string overflow;    /**< The option for signed sums too large; may be empty. */
    };

    /// @brief Holds what one device pass gets beside the host's language arguments.
    struct DevicePassOptions
    {
            std::vector<std::string> target_arguments; /**< What the target adds to the line. */
            std::string output_action;                 /**< Says what an object compile writes. */
            DeviceArithmetic arithmetic;               /**< How the pass computes. */
            std::string precompiled_header;            /**< The pass's own header; may be empty. */
            std::string dependency_file; /**< Where the pass writes its files; may be empty. */
            std::string output;          /**< Where the result goes; empty for a syntax check. */
    };

    /// @brief Builds the command lines of one clang++; it alone knows the front end's SYCL flags.
    class FrontEnd final
    {
        public:
            /**
             * @brief Takes the clang++ and the headers its device passes read first.
             * @param program The path of the clang++, or its name on PATH.
             * @param device_headers The folder of those headers; empty for none.
             */
            explicit FrontEnd(std::string program, std::string device_headers = {});

            /// @brief Returns the path or the name given at construction.
            [[nodiscard]] const std::string& program() const noexcept;

            /// @brief Returns whether the program is one of MSVC's form, `cl` or `clang-cl`.
            [[nodiscard]] bool takes_msvc_options() const;

            /**
             * @brief Returns the command that prints the jobs of a plain host compile.
             * @param arguments The user's line without its SYCL options.
             */
            [[nodiscard]] Command job_query(const std::vector<std::string>& arguments) const;

            /// @brief Returns the command that compiles the source of @p job for a device.
            [[nodiscard]] Command device_pass(const HostJob& job,
                                              const DevicePassOptions& options) const;

            /**
             * @brief Returns the command that compiles the host half of a SYCL source.
             * @param arguments The user's line without its SYCL options.
             */
            [[nodiscard]] Command host_pass(const std::vector<std::string>& arguments,
                                            const HostPassOptions& options) const;

            /**
             * @brief Returns the command that compiles that half as one job of the front end.
             * @param job The arguments of the host's job, as `front_end_jobs` returns them.
             * @param output Where the object goes in place of the job's own path.
             */
            [[nodiscard]] Command host_job(const std::vector<std::string>& job,
                                           const std::string& output,
                                           const HostPassOptions& options) const;

        private:
            std::string program_;        /**< The clang++ to start. */
            std::string device_headers_; /**< The headers a device pass finds before others. */
    };
} // namespace SushiSYCL::Compiler

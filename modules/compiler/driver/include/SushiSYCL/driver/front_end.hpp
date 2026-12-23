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
    /// @brief Builds the command lines of one clang++; it alone knows the front end's SYCL flags.
    class FrontEnd final
    {
        public:
            /// @brief Takes the path of the clang++, or its name on PATH.
            explicit FrontEnd(std::string program);

            /// @brief Returns the path or the name given at construction.
            [[nodiscard]] const std::string& program() const noexcept;

            /// @brief Returns whether the program is one of MSVC's form, `cl` or `clang-cl`.
            [[nodiscard]] bool takes_msvc_options() const;

            /**
             * @brief Returns the command that compiles the host half of a SYCL source.
             * @param arguments The user's line without its SYCL options.
             * @param macros The macros the targets of the line define.
             */
            [[nodiscard]] Command host_pass(const std::vector<std::string>& arguments,
                                            const std::vector<std::string>& macros) const;

        private:
            std::string program_; /**< The clang++ to start. */
    };
} // namespace SushiSYCL::Compiler

/**************************************************************************/
/* sycl_options.hpp                                                       */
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
 * @file sycl_options.hpp
 * @brief Declares the SYCL options of a compile line.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <vector>

namespace SushiSYCL::Compiler
{
    /// @brief Holds the SYCL options of a compile line and what is left without them.
    struct SyclOptions
    {
            bool enabled =
                false; /**< Says whether the last of `-fsycl` and `-fno-sycl` is `-fsycl`. */
            std::vector<std::string> targets; /**< The names the last `-fsycl-targets=` lists. */
            bool has_device_line_tables =
                false; /**< Says whether the line has `-fsycl-device-line-tables`. */
            std::vector<std::string> other_arguments; /**< Every other argument, in order. */
            std::string unknown_option; /**< The first `-fsycl-` option the driver does not know. */
    };

    /**
     * @brief Takes the SYCL options out of a compile line.
     * @param arguments The arguments after the compiler, with their response files read in.
     */
    [[nodiscard]] SyclOptions parse_sycl_options(const std::vector<std::string>& arguments);
} // namespace SushiSYCL::Compiler

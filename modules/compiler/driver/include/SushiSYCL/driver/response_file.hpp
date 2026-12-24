/**************************************************************************/
/* response_file.hpp                                                      */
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
 * @file response_file.hpp
 * @brief Declares the reading and the writing of response files, quoted as GNU tools quote them.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace SushiSYCL::Compiler
{
    /// @brief Returns the text of the file at a UTF-8 path, or nothing when it cannot be read.
    using FileReader = std::function<std::optional<std::string>(const std::string& path)>;

    /// @brief Holds arguments with their response files read in.
    struct ExpandedArguments
    {
            std::vector<std::string>
                arguments;       /**< The arguments, none of them a readable `@file`. */
            std::string problem; /**< Says why a file was refused; empty when none was. */
    };

    /**
     * @brief Replaces every `@file` argument with the arguments the file holds, as clang++ does.
     *
     * A file may name further files. An `@file` that cannot be read stays as it is.
     */
    [[nodiscard]] ExpandedArguments expand_response_files(const std::vector<std::string>& arguments,
                                                          const FileReader& read_file);

    /// @brief Returns the text of a response file that holds @p arguments, one per line.
    [[nodiscard]] std::string response_file_text(const std::vector<std::string>& arguments);
} // namespace SushiSYCL::Compiler

/**************************************************************************/
/* text_file.hpp                                                          */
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
 * @file text_file.hpp
 * @brief Declares the reader of whole text files.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <functional>
#include <optional>
#include <string>

namespace SushiSYCL::Compiler
{
    /// @brief Returns the text of the file at a UTF-8 path, or nothing when it cannot be read.
    using FileReader = std::function<std::optional<std::string>(const std::string& path)>;

    /// @brief Reads the file at @p path from the disk; a relative path starts at the working directory.
    [[nodiscard]] std::optional<std::string> read_text_file(const std::string& path);
} // namespace SushiSYCL::Compiler

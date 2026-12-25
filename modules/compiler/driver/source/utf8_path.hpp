/**************************************************************************/
/* utf8_path.hpp                                                          */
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
 * @file utf8_path.hpp
 * @brief Declares the ways between UTF-8 text and a path of the standard library.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <filesystem>
#include <string>

namespace SushiSYCL::Compiler
{
    /// @brief Returns the path UTF-8 @p text names.
    [[nodiscard]] inline std::filesystem::path to_path(const std::string& text)
    {
        return {std::u8string(text.begin(), text.end())};
    }

    /// @brief Returns @p path as UTF-8.
    [[nodiscard]] inline std::string to_text(const std::filesystem::path& path)
    {
        const std::u8string text = path.u8string();
        return {text.begin(), text.end()};
    }
} // namespace SushiSYCL::Compiler

/**************************************************************************/
/* system_file_store_windows.cpp                                          */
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
 * @file system_file_store_windows.cpp
 * @brief Names a file behind a path longer than the 260 characters most Windows programs take.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/system_file_store.hpp>

#if defined(_WIN32)

#include <cstddef>
#include <filesystem>
#include <string_view>
#include <system_error>

#include "utf8_path.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief The characters Windows takes for a folder; it takes 12 more for a file.
        constexpr std::size_t K_LONGEST_PATH = 247;
    } // namespace

    std::string SystemFileStore::path_for_tools(const std::string& path) const
    {
        std::error_code error;
        const std::filesystem::path whole = std::filesystem::absolute(to_path(path), error);
        const std::wstring_view name = whole.native();
        if (error || name.size() <= K_LONGEST_PATH || name.starts_with(LR"(\\?\)"))
        {
            return path;
        }
        const bool is_on_a_server = name.starts_with(LR"(\\)");
        return (is_on_a_server ? R"(\\?\UNC\)" : R"(\\?\)") +
               to_text(name.substr(is_on_a_server ? 2 : 0));
    }
} // namespace SushiSYCL::Compiler

#endif

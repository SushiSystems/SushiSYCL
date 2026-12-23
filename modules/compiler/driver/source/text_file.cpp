/**************************************************************************/
/* text_file.cpp                                                          */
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
 * @file text_file.cpp
 * @brief Defines the reader of whole text files.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/text_file.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>

namespace SushiSYCL::Compiler
{
    std::optional<std::string> read_text_file(const std::string& path)
    {
        std::ifstream file(std::filesystem::path(std::u8string(path.begin(), path.end())),
                           std::ios::binary);
        if (!file)
        {
            return std::nullopt;
        }
        std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        if (file.bad())
        {
            return std::nullopt;
        }
        return text;
    }
} // namespace SushiSYCL::Compiler

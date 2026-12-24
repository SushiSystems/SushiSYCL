/**************************************************************************/
/* system_file_store.cpp                                                  */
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
 * @file system_file_store.cpp
 * @brief Implements the file store over the file system.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/system_file_store.hpp>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns the path UTF-8 @p text names.
        std::filesystem::path to_path(const std::string& text)
        {
            return {std::u8string(text.begin(), text.end())};
        }
    } // namespace

    std::optional<std::string> SystemFileStore::read(const std::string& path) const
    {
        std::ifstream file(to_path(path), std::ios::binary);
        if (!file)
        {
            return std::nullopt;
        }
        std::string bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        if (file.bad())
        {
            return std::nullopt;
        }
        return bytes;
    }

    bool SystemFileStore::write(const std::string& path, const std::string& bytes)
    {
        std::ofstream file(to_path(path), std::ios::binary | std::ios::trunc);
        file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        file.close();
        return !file.fail();
    }

    bool SystemFileStore::create_folder(const std::string& path)
    {
        remove_folder(path);
        std::error_code error;
        std::filesystem::create_directories(to_path(path), error);
        return !error;
    }

    void SystemFileStore::remove_folder(const std::string& path) noexcept
    {
        std::error_code error;
        std::filesystem::remove_all(to_path(path), error);
    }
} // namespace SushiSYCL::Compiler

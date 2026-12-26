/**************************************************************************/
/* memory_files.hpp                                                       */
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
 * @file memory_files.hpp
 * @brief Declares a file store in memory for the tests of the compiler driver.
 * @author Mustafa Garip
 * @see tests/compiler/memory_files.hpp/README.md
 */

#pragma once

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <SushiSYCL/driver/file_store.hpp>

/// @brief Holds files in a map and folders in a list.
class MemoryFiles final : public SushiSYCL::Compiler::FileStore
{
    public:
        std::optional<std::string> read(const std::string& path) const override
        {
            const auto file = files.find(path);
            return file == files.end() ? std::nullopt : std::optional<std::string>(file->second);
        }

        bool write(const std::string& path, const std::string& bytes) override
        {
            files[path] = bytes;
            return true;
        }

        bool move(const std::string& from, const std::string& to) override
        {
            auto file = files.extract(from);
            if (file.empty())
            {
                return false;
            }
            files[to] = std::move(file.mapped());
            return true;
        }

        bool create_folder(const std::string& path) override
        {
            folders.push_back(path);
            return takes_folders;
        }

        void remove_folder(const std::string& path) noexcept override
        {
            std::erase(folders, path);
        }

        std::string path_for_tools(const std::string& path) const override
        {
            return prefix_for_tools + path;
        }

        /// @brief Returns the bytes of the file at @p path, empty when there is none.
        std::string text(const std::string& path) const
        {
            return read(path).value_or("");
        }

        std::map<std::string, std::string> files; /**< The files under their paths. */
        std::vector<std::string> folders;         /**< The folders that were not removed. */
        bool takes_folders = true;                /**< Says whether a folder can be created. */
        std::string prefix_for_tools;             /**< Stands before a path a tool is given. */
};

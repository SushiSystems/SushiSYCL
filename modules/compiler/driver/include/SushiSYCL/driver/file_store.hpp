/**************************************************************************/
/* file_store.hpp                                                         */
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
 * @file file_store.hpp
 * @brief Declares how the driver reaches the files of a compile.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <optional>
#include <string>

namespace SushiSYCL::Compiler
{
    /// @brief Reads and writes files whose paths are UTF-8; a relative path starts at the working
    /// directory.
    class FileStore
    {
        public:
            virtual ~FileStore() = default;

            /// @brief Returns the bytes of the file at @p path, or nothing when it cannot be read.
            [[nodiscard]] virtual std::optional<std::string>
            read(const std::string& path) const = 0;

            /// @brief Replaces the file at @p path with @p bytes and returns whether all were written.
            [[nodiscard]] virtual bool write(const std::string& path, const std::string& bytes) = 0;

            /// @brief Puts the file at @p from in the place of the one at @p to, which may be missing,
            /// and returns whether it is there.
            [[nodiscard]] virtual bool move(const std::string& from, const std::string& to) = 0;

            /// @brief Creates the folder at @p path, empty, and returns whether it is there.
            [[nodiscard]] virtual bool create_folder(const std::string& path) = 0;

            /// @brief Deletes the folder at @p path with everything in it.
            virtual void remove_folder(const std::string& path) noexcept = 0;

            /**
             * @brief Returns the name by which a vendor's tool opens the file at @p path.
             *
             * It differs from @p path where the system lets only some programs open a path that long.
             */
            [[nodiscard]] virtual std::string path_for_tools(const std::string& path) const = 0;
    };
} // namespace SushiSYCL::Compiler

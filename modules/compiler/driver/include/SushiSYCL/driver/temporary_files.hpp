/**************************************************************************/
/* temporary_files.hpp                                                    */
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
 * @file temporary_files.hpp
 * @brief Declares where the passes of one source leave files for each other.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <string_view>

namespace SushiSYCL::Compiler
{
    class FileStore;

    /// @brief Returns whether @p argument asks clang++ to keep its temporary files.
    [[nodiscard]] bool keeps_temporary_files(std::string_view argument) noexcept;

    /// @brief Holds the folder of one compile and deletes it at the end.
    class TemporaryFiles final
    {
        public:
            /**
             * @brief Creates the folder beside the object at @p object.
             * @param is_kept Whether the folder stays after the compile.
             */
            TemporaryFiles(FileStore& files, const std::string& object, bool is_kept);

            TemporaryFiles(const TemporaryFiles&) = delete;
            TemporaryFiles& operator=(const TemporaryFiles&) = delete;
            TemporaryFiles(TemporaryFiles&&) = delete;
            TemporaryFiles& operator=(TemporaryFiles&&) = delete;
            ~TemporaryFiles();

            /// @brief Returns whether the folder is there.
            [[nodiscard]] bool is_ready() const noexcept;

            /// @brief Returns the path of the folder.
            [[nodiscard]] const std::string& folder() const noexcept;

            /// @brief Returns the path of the file @p name in the folder.
            [[nodiscard]] std::string path_of(std::string_view name) const;

        private:
            FileStore& files_;   /**< Holds the folder. */
            std::string folder_; /**< The folder's path. */
            bool is_kept_;       /**< Says whether the folder stays. */
            bool is_ready_;      /**< Says whether the folder was created. */
    };
} // namespace SushiSYCL::Compiler

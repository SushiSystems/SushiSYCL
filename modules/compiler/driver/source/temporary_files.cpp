/**************************************************************************/
/* temporary_files.cpp                                                    */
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
 * @file temporary_files.cpp
 * @brief Implements the folder of one compile.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/temporary_files.hpp>

#include <SushiSYCL/driver/file_store.hpp>

namespace SushiSYCL::Compiler
{
    bool keeps_temporary_files(std::string_view argument) noexcept
    {
        const std::string_view option = argument.substr(argument.starts_with("--") ? 1 : 0);
        return option == "-save-temps" || option.starts_with("-save-temps=");
    }

    TemporaryFiles::TemporaryFiles(FileStore& files, const std::string& object, bool is_kept)
        : files_(files),
          folder_(object + ".sushisycl"),
          is_kept_(is_kept),
          is_ready_(files.create_folder(folder_))
    {
    }

    TemporaryFiles::~TemporaryFiles()
    {
        if (is_ready_ && !is_kept_)
        {
            files_.remove_folder(folder_);
        }
    }

    bool TemporaryFiles::is_ready() const noexcept
    {
        return is_ready_;
    }

    const std::string& TemporaryFiles::folder() const noexcept
    {
        return folder_;
    }

    std::string TemporaryFiles::path_of(std::string_view name) const
    {
        return folder_ + "/" + std::string(name);
    }
} // namespace SushiSYCL::Compiler

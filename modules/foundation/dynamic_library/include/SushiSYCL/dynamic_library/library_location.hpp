/**************************************************************************/
/* library_location.hpp                                                   */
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
 * @file library_location.hpp
 * @brief Declares how shared library files are named, found by address and kept loaded.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace SushiSYCL
{
    /// @brief Returns the file name of the shared library @p name on this system.
    [[nodiscard]] std::string library_file_name(std::string_view name);

    /// @brief Returns the absolute path of the binary that holds @p address, or an empty path.
    [[nodiscard]] std::filesystem::path library_holding(const void* address);

    /**
     * @brief Keeps the shared library that holds @p address loaded until the process ends.
     *
     * @return False when no shared library holds it; the program itself is never unloaded.
     */
    bool pin_library_holding(const void* address);
} // namespace SushiSYCL

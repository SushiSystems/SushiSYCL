/**************************************************************************/
/* version.hpp                                                            */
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
 * @file version.hpp
 * @brief Declares the version of the SushiSYCL library.
 * @author Mustafa Garip
 * @see modules/foundation/version/README.md
 */

#pragma once

#include <string_view>

#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL
{
    /// @brief Major number of the library version.
    inline constexpr int K_VERSION_MAJOR = 0;

    /// @brief Minor number of the library version.
    inline constexpr int K_VERSION_MINOR = 0;

    /// @brief Patch number of the library version.
    inline constexpr int K_VERSION_PATCH = 0;

    /// @brief The library version as dotted numbers; the configure step compares it with the
    ///        version `project()` declares in CMakeLists.txt.
    inline constexpr std::string_view K_VERSION_STRING = "0.0.0";

    /**
     * @brief Returns the version of the loaded library as dotted numbers, which differs from
     *        K_VERSION_STRING when the caller's headers are of another release.
     */
    [[nodiscard]] SUSHISYCL_API std::string_view runtime_version() noexcept;
} // namespace SushiSYCL

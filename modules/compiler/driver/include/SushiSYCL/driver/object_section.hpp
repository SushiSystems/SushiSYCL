/**************************************************************************/
/* object_section.hpp                                                     */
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
 * @file object_section.hpp
 * @brief Declares how a section of a finished object file gets its contents.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace SushiSYCL::Compiler
{
    /// @brief Says what became of a section.
    enum class SectionFillStatus : std::uint8_t
    {
        Ok,            /**< The section has the contents. */
        UnknownFormat, /**< The file is no 64-bit little-endian ELF or COFF object. */
        NoSection,     /**< The object has no section of the name. */
        TooLarge,      /**< The object cannot hold a section that ends so far behind its start. */
    };

    /**
     * @brief Gives the section @p name of the object file in @p object the contents @p contents.
     *
     * They go behind everything else in the file and the section then points to them.
     * @param name At most eight characters, as a COFF object keeps longer ones elsewhere.
     * @pre No relocation of the section lies behind its first bytes that @p contents replaces.
     */
    [[nodiscard]] SectionFillStatus fill_section(std::string& object, std::string_view name,
                                                 std::string_view contents);
} // namespace SushiSYCL::Compiler

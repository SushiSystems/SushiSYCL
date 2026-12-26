/**************************************************************************/
/* coff_section.hpp                                                       */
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
 * @file coff_section.hpp
 * @brief Declares the sections of a COFF object for a 64-bit machine.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string_view>

#include <SushiSYCL/driver/object_section.hpp>

namespace SushiSYCL::Compiler
{
    class ObjectBytes;

    /// @brief Returns whether @p object is such an object, with the short or the long header.
    [[nodiscard]] bool is_coff(const ObjectBytes& object);

    /// @brief Fills a section as `fill_section` says.
    /// @pre @p object is such an object.
    [[nodiscard]] SectionFillStatus fill_coff_section(ObjectBytes& object, std::string_view name,
                                                      std::string_view contents);
} // namespace SushiSYCL::Compiler

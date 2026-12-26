/**************************************************************************/
/* object_section.cpp                                                     */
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
 * @file object_section.cpp
 * @brief Implements the choice of an object file's format.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/object_section.hpp>

#include "coff_section.hpp"
#include "elf_section.hpp"
#include "object_bytes.hpp"

namespace SushiSYCL::Compiler
{
    SectionFillStatus fill_section(std::string& object, std::string_view name,
                                   std::string_view contents)
    {
        ObjectBytes bytes(object);
        if (is_elf(bytes))
        {
            return fill_elf_section(bytes, name, contents);
        }
        return is_coff(bytes) ? fill_coff_section(bytes, name, contents)
                              : SectionFillStatus::UnknownFormat;
    }
} // namespace SushiSYCL::Compiler

/**************************************************************************/
/* elf_section.cpp                                                        */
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
 * @file elf_section.cpp
 * @brief Implements the contents of a section of an ELF object.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include "elf_section.hpp"

#include <cstddef>
#include <cstdint>

#include "object_bytes.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief The magic, the class of 64 bits and the byte order of an object that is read here.
        constexpr std::string_view K_ELF_START = "\x7f"
                                                 "ELF\x02\x01";

        /// @brief Offsets of the file header's fields.
        constexpr std::size_t K_SECTIONS_OFFSET = 0x28;
        constexpr std::size_t K_SECTION_SIZE_OFFSET = 0x3A;
        constexpr std::size_t K_SECTION_COUNT_OFFSET = 0x3C;
        constexpr std::size_t K_NAMES_INDEX_OFFSET = 0x3E;

        /// @brief Offsets of a section header's fields.
        constexpr std::size_t K_CONTENTS_OFFSET = 0x18;
        constexpr std::size_t K_SIZE_OFFSET = 0x20;
        constexpr std::size_t K_LINK_OFFSET = 0x28;
        constexpr std::size_t K_ALIGNMENT_OFFSET = 0x30;

        /// @brief Stands for an index of the names' section that the first section header holds.
        constexpr std::uint16_t K_INDEX_ELSEWHERE = 0xFFFF;

        /// @brief Returns the offset of the header of the section @p name, or 0 without one.
        std::size_t find_section(const ObjectBytes& object, std::string_view name)
        {
            const std::size_t sections = object.number_at<std::uint64_t>(K_SECTIONS_OFFSET);
            const std::size_t size = object.number_at<std::uint16_t>(K_SECTION_SIZE_OFFSET);
            if (sections == 0 || size == 0)
            {
                return 0;
            }
            std::size_t count = object.number_at<std::uint16_t>(K_SECTION_COUNT_OFFSET);
            if (count == 0)
            {
                count = object.number_at<std::uint64_t>(sections + K_SIZE_OFFSET);
            }
            std::size_t names_index = object.number_at<std::uint16_t>(K_NAMES_INDEX_OFFSET);
            if (names_index == K_INDEX_ELSEWHERE)
            {
                names_index = object.number_at<std::uint32_t>(sections + K_LINK_OFFSET);
            }
            const std::size_t names =
                object.number_at<std::uint64_t>(sections + names_index * size + K_CONTENTS_OFFSET);
            const std::string terminated = std::string(name) + '\0';
            for (std::size_t header = sections;
                 header < object.size() && header < sections + count * size; header += size)
            {
                const std::size_t found = names + object.number_at<std::uint32_t>(header);
                if (object.text_at(found, terminated.size()) == terminated)
                {
                    return header;
                }
            }
            return 0;
        }
    } // namespace

    bool is_elf(const ObjectBytes& object)
    {
        return object.text_at(0, K_ELF_START.size()) == K_ELF_START;
    }

    SectionFillStatus fill_elf_section(ObjectBytes& object, std::string_view name,
                                       std::string_view contents)
    {
        const std::size_t header = find_section(object, name);
        if (header == 0)
        {
            return SectionFillStatus::NoSection;
        }
        const std::size_t alignment =
            object.number_at<std::uint64_t>(header + K_ALIGNMENT_OFFSET);
        const std::uint64_t offset = object.append(contents, alignment == 0 ? 1 : alignment);
        object.replace<std::uint64_t>(header + K_CONTENTS_OFFSET, offset);
        object.replace<std::uint64_t>(header + K_SIZE_OFFSET, contents.size());
        return SectionFillStatus::Ok;
    }
} // namespace SushiSYCL::Compiler

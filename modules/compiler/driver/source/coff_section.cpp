/**************************************************************************/
/* coff_section.cpp                                                       */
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
 * @file coff_section.cpp
 * @brief Implements the contents of a section of a COFF object.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include "coff_section.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

#include "object_bytes.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Lists the machines, x86-64 and AArch64.
        constexpr std::array<std::uint16_t, 2> K_MACHINES{0x8664, 0xAA64};

        /// @brief Stands in the long header where the short one counts the sections.
        constexpr std::uint16_t K_LONG_HEADER = 0xFFFF;

        /// @brief The first version of the long header that lists sections.
        constexpr std::uint16_t K_FIRST_LONG_VERSION = 2;

        constexpr std::size_t K_SHORT_HEADER_SIZE = 20;
        constexpr std::size_t K_LONG_HEADER_SIZE = 56;
        constexpr std::size_t K_SECTION_HEADER_SIZE = 40;
        constexpr std::size_t K_NAME_SIZE = 8;
        constexpr std::size_t K_SHORT_SYMBOL_SIZE = 18;
        constexpr std::size_t K_LONG_SYMBOL_SIZE = 20;

        /// @brief Offsets of a section header's fields.
        constexpr std::size_t K_SIZE_OFFSET = 16;
        constexpr std::size_t K_CONTENTS_OFFSET = 20;

        /// @brief The storage class of a symbol that stands for its section.
        constexpr std::uint8_t K_STATIC_SYMBOL = 3;

        /// @brief Holds where an object keeps its sections and symbols.
        struct Tables
        {
                std::size_t sections;     /**< The offset of the first section header. */
                std::size_t section_count;
                std::size_t symbols;      /**< The offset of the first symbol. */
                std::size_t symbol_count; /**< Counts a symbol's further records too. */
                std::size_t symbol_size;
        };

        /// @brief Returns the tables of @p object, or nothing for another file.
        std::optional<Tables> read_tables(const ObjectBytes& object)
        {
            const auto is_machine = [&object](std::size_t offset)
            {
                return std::ranges::contains(K_MACHINES,
                                             object.number_at<std::uint16_t>(offset));
            };
            if (is_machine(0))
            {
                return Tables{K_SHORT_HEADER_SIZE + object.number_at<std::uint16_t>(16),
                              object.number_at<std::uint16_t>(2),
                              object.number_at<std::uint32_t>(8),
                              object.number_at<std::uint32_t>(12), K_SHORT_SYMBOL_SIZE};
            }
            if (object.number_at<std::uint16_t>(0) == 0 &&
                object.number_at<std::uint16_t>(2) == K_LONG_HEADER &&
                object.number_at<std::uint16_t>(4) >= K_FIRST_LONG_VERSION && is_machine(6))
            {
                return Tables{K_LONG_HEADER_SIZE, object.number_at<std::uint32_t>(44),
                              object.number_at<std::uint32_t>(48),
                              object.number_at<std::uint32_t>(52), K_LONG_SYMBOL_SIZE};
            }
            return std::nullopt;
        }

        /// @brief Returns the offset of the header of the section @p name, or 0 without one.
        std::size_t find_section(const ObjectBytes& object, const Tables& tables,
                                 std::string_view name)
        {
            for (std::size_t index = 0; index < tables.section_count; ++index)
            {
                const std::size_t header = tables.sections + index * K_SECTION_HEADER_SIZE;
                if (object.text_at(header, K_NAME_SIZE) == name)
                {
                    return header;
                }
            }
            return 0;
        }

        /// @brief Writes @p size where the symbol of the section @p name repeats its size.
        void replace_symbol_size(ObjectBytes& object, const Tables& tables, std::string_view name,
                                 std::uint32_t size)
        {
            std::size_t further = 0;
            for (std::size_t index = 0; index < tables.symbol_count; index += 1 + further)
            {
                const std::size_t symbol = tables.symbols + index * tables.symbol_size;
                const std::size_t next = symbol + tables.symbol_size;
                further = object.number_at<std::uint8_t>(next - 1);
                if (further != 0 && next + sizeof(size) <= object.size() &&
                    object.number_at<std::uint8_t>(next - 2) == K_STATIC_SYMBOL &&
                    object.text_at(symbol, K_NAME_SIZE) == name)
                {
                    object.replace(next, size);
                    return;
                }
            }
        }
    } // namespace

    bool is_coff(const ObjectBytes& object)
    {
        return read_tables(object).has_value();
    }

    SectionFillStatus fill_coff_section(ObjectBytes& object, std::string_view name,
                                        std::string_view contents)
    {
        constexpr std::size_t K_ALIGNMENT = 16;
        const Tables tables = *read_tables(object);
        std::string padded(name);
        padded.resize(std::max(name.size(), K_NAME_SIZE), '\0');
        const std::size_t header = find_section(object, tables, padded);
        if (header == 0)
        {
            return SectionFillStatus::NoSection;
        }
        if (object.size() + K_ALIGNMENT + contents.size() >
            std::numeric_limits<std::uint32_t>::max())
        {
            return SectionFillStatus::TooLarge;
        }
        const auto size = static_cast<std::uint32_t>(contents.size());
        replace_symbol_size(object, tables, padded, size);
        const auto offset = static_cast<std::uint32_t>(object.append(contents, K_ALIGNMENT));
        object.replace(header + K_SIZE_OFFSET, size);
        object.replace(header + K_CONTENTS_OFFSET, offset);
        return SectionFillStatus::Ok;
    }
} // namespace SushiSYCL::Compiler

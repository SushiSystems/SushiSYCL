/**************************************************************************/
/* minimal_objects.hpp                                                    */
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
 * @file minimal_objects.hpp
 * @brief Builds object files that hold one section, field by field as their formats say.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

/// @brief Holds an object file and where its fields about the section `.syimage` lie.
struct MinimalObject
{
        std::string bytes;           /**< The file. */
        std::size_t offset_field;    /**< Where the header keeps the offset of the contents. */
        std::size_t size_field;      /**< Where it keeps their size. */
        std::size_t field_size;      /**< The bytes of both fields. */
        std::size_t symbol_size = 0; /**< Where the section's symbol repeats the size, if it does. */

        /// @brief Returns the little-endian number of @p size bytes at @p offset.
        [[nodiscard]] std::size_t number_at(std::size_t offset, std::size_t size) const
        {
            std::size_t number = 0;
            for (std::size_t byte = size; byte > 0; --byte)
            {
                number = number * 256 + static_cast<unsigned char>(bytes[offset + byte - 1]);
            }
            return number;
        }

        /// @brief Returns where the contents of the section start.
        [[nodiscard]] std::size_t contents_offset() const
        {
            return number_at(offset_field, field_size);
        }

        /// @brief Returns the contents of the section.
        [[nodiscard]] std::string contents() const
        {
            return bytes.substr(contents_offset(), number_at(size_field, field_size));
        }
};

/// @brief Writes @p number over the @p size bytes of @p bytes at @p offset.
inline void put(std::string& bytes, std::size_t offset, std::size_t size, std::size_t number)
{
    for (std::size_t byte = 0; byte < size; ++byte, number /= 256)
    {
        bytes[offset + byte] = static_cast<char>(number % 256);
    }
}

/// @brief Returns an ELF object with an empty section, `.syimage` of 16 zeros and the names.
inline MinimalObject minimal_elf()
{
    using namespace std::string_view_literals;
    constexpr std::size_t K_CONTENTS = 64;
    constexpr std::size_t K_NAMES = 80;
    constexpr std::size_t K_HEADERS = 104;
    constexpr std::size_t K_HEADER_SIZE = 64;
    constexpr std::string_view K_NAMES_TEXT = "\0.syimage\0.shstrtab\0"sv;
    constexpr std::size_t K_IMAGE_HEADER = K_HEADERS + K_HEADER_SIZE;
    constexpr std::size_t K_NAMES_HEADER = K_IMAGE_HEADER + K_HEADER_SIZE;

    std::string file(K_NAMES_HEADER + K_HEADER_SIZE, '\0');
    file.replace(0, 6, "\x7f"
                       "ELF\x02\x01");
    put(file, 0x28, 8, K_HEADERS);
    put(file, 0x3A, 2, K_HEADER_SIZE);
    put(file, 0x3C, 2, 3);
    put(file, 0x3E, 2, 2);
    file.replace(K_NAMES, K_NAMES_TEXT.size(), K_NAMES_TEXT);
    put(file, K_IMAGE_HEADER, 4, 1);
    put(file, K_IMAGE_HEADER + 0x18, 8, K_CONTENTS);
    put(file, K_IMAGE_HEADER + 0x20, 8, 16);
    put(file, K_IMAGE_HEADER + 0x30, 8, 16);
    put(file, K_NAMES_HEADER, 4, 10);
    put(file, K_NAMES_HEADER + 0x18, 8, K_NAMES);
    put(file, K_NAMES_HEADER + 0x20, 8, K_NAMES_TEXT.size());
    return {file, K_IMAGE_HEADER + 0x18, K_IMAGE_HEADER + 0x20, 8};
}

/**
 * @brief Returns a COFF object with `.syimage` of 16 zeros and the symbol of that section.
 * @param has_long_header Whether it has the header of an object with very many sections.
 */
inline MinimalObject minimal_coff(bool has_long_header)
{
    constexpr std::size_t K_MACHINE = 0x8664;
    constexpr std::size_t K_SECTION_HEADER_SIZE = 40;
    constexpr std::size_t K_CONTENTS_SIZE = 16;
    const std::size_t header = has_long_header ? 56 : 20;
    const std::size_t symbol_size = has_long_header ? 20 : 18;
    const std::size_t contents = header + K_SECTION_HEADER_SIZE;
    const std::size_t symbols = contents + K_CONTENTS_SIZE;

    std::string file(symbols + 2 * symbol_size, '\0');
    if (has_long_header)
    {
        put(file, 2, 2, 0xFFFF);
        put(file, 4, 2, 2);
        put(file, 6, 2, K_MACHINE);
        put(file, 44, 4, 1);
        put(file, 48, 4, symbols);
        put(file, 52, 4, 2);
    }
    else
    {
        put(file, 0, 2, K_MACHINE);
        put(file, 2, 2, 1);
        put(file, 8, 4, symbols);
        put(file, 12, 4, 2);
    }
    file.replace(header, 8, ".syimage");
    put(file, header + 16, 4, K_CONTENTS_SIZE);
    put(file, header + 20, 4, contents);
    file.replace(symbols, 8, ".syimage");
    put(file, symbols + symbol_size - 2, 1, 3);
    put(file, symbols + symbol_size - 1, 1, 1);
    put(file, symbols + symbol_size, 4, K_CONTENTS_SIZE);
    return {file, header + 20, header + 16, 4, symbols + symbol_size};
}

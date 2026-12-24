/**************************************************************************/
/* code_object_kernels.cpp                                                */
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
 * @file code_object_kernels.cpp
 * @brief Implements the reader of a code object's symbols.
 * @author Mustafa Garip
 * @see modules/compiler/amdgcn_target/README.md
 */

#include "code_object_kernels.hpp"

#include <cstddef>
#include <cstdint>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::string_view K_ELF64_LITTLE_ENDIAN = "\x7f"
                                                           "ELF\x02\x01";
        constexpr std::string_view K_DESCRIPTOR_SUFFIX = ".kd";
        constexpr std::uint64_t K_DYNAMIC_SYMBOLS = 11;
        constexpr std::size_t K_SECTION_SIZE = 64;
        constexpr std::size_t K_SYMBOL_SIZE = 24;

        /// @brief Reads the numbers of an ELF file; a read past the end marks the file as broken.
        class ElfReader final
        {
            public:
                /// @brief Takes the bytes of the file, which outlive the reader.
                explicit ElfReader(std::string_view bytes) noexcept : bytes_(bytes)
                {
                }

                /// @brief Returns the little-endian number of @p size bytes at @p offset.
                [[nodiscard]] std::uint64_t number(std::uint64_t offset, std::size_t size) noexcept
                {
                    if (offset > bytes_.size() || bytes_.size() - offset < size)
                    {
                        is_broken_ = true;
                        return 0;
                    }
                    std::uint64_t value = 0;
                    for (std::size_t index = size; index > 0; --index)
                    {
                        const char byte = bytes_[static_cast<std::size_t>(offset) + index - 1];
                        value = value << 8U | static_cast<unsigned char>(byte);
                    }
                    return value;
                }

                /// @brief Returns the text at @p offset up to its zero byte.
                [[nodiscard]] std::string_view text(std::uint64_t offset) noexcept
                {
                    const std::size_t end = offset < bytes_.size()
                                                ? bytes_.find('\0', static_cast<std::size_t>(offset))
                                                : std::string_view::npos;
                    if (end == std::string_view::npos)
                    {
                        is_broken_ = true;
                        return {};
                    }
                    return bytes_.substr(static_cast<std::size_t>(offset),
                                         end - static_cast<std::size_t>(offset));
                }

                /// @brief Returns whether a read left the file.
                [[nodiscard]] bool is_broken() const noexcept
                {
                    return is_broken_;
                }

            private:
                std::string_view bytes_; /**< The whole file. */
                bool is_broken_ = false; /**< Is set by a read past the end. */
        };

        /// @brief Holds the fields of a section the search uses.
        struct Section
        {
                std::uint64_t type;   /**< Says what the section holds. */
                std::uint64_t offset; /**< Where its bytes start in the file. */
                std::uint64_t size;   /**< How many bytes it has. */
                std::uint64_t link;   /**< The number of the section with its texts. */
        };

        /// @brief Reads the header of the section numbered @p index.
        Section read_section(ElfReader& elf, std::uint64_t index)
        {
            const std::uint64_t header = elf.number(0x28, 8) + index * K_SECTION_SIZE;
            return {elf.number(header + 0x04, 4), elf.number(header + 0x18, 8),
                    elf.number(header + 0x20, 8), elf.number(header + 0x28, 4)};
        }

        /// @brief Adds the kernels of the symbol table @p symbols to @p names.
        void add_kernels(ElfReader& elf, const Section& symbols, std::vector<std::string>& names)
        {
            const Section texts = read_section(elf, symbols.link);
            const std::uint64_t count = symbols.size / K_SYMBOL_SIZE;
            for (std::uint64_t index = 0; index < count && !elf.is_broken(); ++index)
            {
                const std::uint64_t name = elf.number(symbols.offset + index * K_SYMBOL_SIZE, 4);
                std::string_view symbol = elf.text(texts.offset + name);
                // The descriptor of a kernel is what HIP finds the kernel by.
                if (symbol.ends_with(K_DESCRIPTOR_SUFFIX))
                {
                    symbol.remove_suffix(K_DESCRIPTOR_SUFFIX.size());
                    names.emplace_back(symbol);
                }
            }
        }
    } // namespace

    std::optional<std::vector<std::string>> code_object_kernels(std::string_view object)
    {
        if (!object.starts_with(K_ELF64_LITTLE_ENDIAN))
        {
            return std::nullopt;
        }
        ElfReader elf(object);
        std::vector<std::string> names;
        const std::uint64_t count = elf.number(0x3C, 2);
        for (std::uint64_t index = 0; index < count && !elf.is_broken(); ++index)
        {
            const Section section = read_section(elf, index);
            if (section.type == K_DYNAMIC_SYMBOLS)
            {
                add_kernels(elf, section, names);
            }
        }
        if (elf.is_broken())
        {
            return std::nullopt;
        }
        return names;
    }
} // namespace SushiSYCL::Compiler

/**************************************************************************/
/* spirv_kernels.cpp                                                      */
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
 * @file spirv_kernels.cpp
 * @brief Implements the reader of a SPIR-V module's entry points.
 * @author Mustafa Garip
 * @see modules/compiler/spirv_target/README.md
 */

#include "spirv_kernels.hpp"

#include <cstddef>
#include <cstdint>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::uint32_t K_MAGIC = 0x07230203;
        constexpr std::uint32_t K_ENTRY_POINT = 15;
        constexpr std::size_t K_WORD = 4;
        constexpr std::size_t K_HEADER_WORDS = 5;
        constexpr std::size_t K_ENTRY_NAME_WORD = 3;

        /// @brief Returns the word numbered @p index of @p module.
        std::uint32_t word_at(std::string_view module, std::size_t index)
        {
            std::uint32_t word = 0;
            for (std::size_t byte = K_WORD; byte > 0; --byte)
            {
                const char part = module[index * K_WORD + byte - 1];
                word = word << 8U | static_cast<unsigned char>(part);
            }
            return word;
        }
    } // namespace

    std::optional<std::vector<std::string>> spirv_kernels(std::string_view module)
    {
        const std::size_t words = module.size() / K_WORD;
        if (module.size() % K_WORD != 0 || words < K_HEADER_WORDS || word_at(module, 0) != K_MAGIC)
        {
            return std::nullopt;
        }
        std::vector<std::string> names;
        std::size_t position = K_HEADER_WORDS;
        while (position < words)
        {
            const std::uint32_t first = word_at(module, position);
            const std::size_t length = first >> 16U;
            if (length == 0 || length > words - position)
            {
                return std::nullopt;
            }
            if ((first & 0xFFFFU) == K_ENTRY_POINT && length > K_ENTRY_NAME_WORD)
            {
                const std::string_view text = module.substr((position + K_ENTRY_NAME_WORD) * K_WORD,
                                                            (length - K_ENTRY_NAME_WORD) * K_WORD);
                names.emplace_back(text.substr(0, text.find('\0')));
            }
            position += length;
        }
        return names;
    }
} // namespace SushiSYCL::Compiler

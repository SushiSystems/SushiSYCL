/**************************************************************************/
/* spirv_instructions.cpp                                                 */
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
 * @file spirv_instructions.cpp
 * @brief Splits the words of a SPIR-V module into instructions.
 * @author Mustafa Garip
 * @see modules/compiler/spirv_target/README.md
 */

#include "spirv_instructions.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::uint32_t K_MAGIC = 0x07230203;

        /// @brief Returns the word numbered @p index of @p module.
        std::uint32_t word_at(std::string_view module, std::size_t index)
        {
            std::uint32_t word = 0;
            for (std::size_t byte = SpirvInstructions::K_WORD; byte > 0; --byte)
            {
                const char part = module[index * SpirvInstructions::K_WORD + byte - 1];
                word = word << 8U | static_cast<unsigned char>(part);
            }
            return word;
        }
    } // namespace

    SpirvInstructions::SpirvInstructions(std::string_view module) noexcept : module_(module)
    {
    }

    std::optional<SpirvInstructions> SpirvInstructions::read(std::string_view module)
    {
        const std::size_t words = module.size() / K_WORD;
        if (module.size() % K_WORD != 0 || words < K_HEADER_WORDS || word_at(module, 0) != K_MAGIC)
        {
            return std::nullopt;
        }
        SpirvInstructions instructions(module);
        std::size_t position = K_HEADER_WORDS;
        while (position < words)
        {
            const std::uint32_t first = word_at(module, position);
            const std::uint32_t length = first >> 16U;
            if (length == 0 || length > words - position)
            {
                return std::nullopt;
            }
            instructions.list_.push_back({first & 0xFFFFU, length, position});
            position += length;
        }
        return instructions;
    }

    std::uint32_t SpirvInstructions::word(const SpirvInstruction& instruction,
                                          std::size_t index) const
    {
        return index < instruction.length ? word_at(module_, instruction.position + index) : 0;
    }

    std::string_view SpirvInstructions::text(const SpirvInstruction& instruction,
                                             std::size_t index) const
    {
        if (index >= instruction.length)
        {
            return {};
        }
        const std::string_view rest = bytes(instruction).substr(index * K_WORD);
        return rest.substr(0, rest.find('\0'));
    }

    std::string_view SpirvInstructions::bytes(const SpirvInstruction& instruction) const
    {
        return module_.substr(instruction.position * K_WORD, instruction.length * K_WORD);
    }
} // namespace SushiSYCL::Compiler

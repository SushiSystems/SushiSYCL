/**************************************************************************/
/* spirv_instructions.hpp                                                 */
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
 * @file spirv_instructions.hpp
 * @brief Declares SpirvInstructions, the words of a SPIR-V module instruction by instruction.
 * @author Mustafa Garip
 * @see modules/compiler/spirv_target/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace SushiSYCL::Compiler
{
    /// @brief Says where an instruction stands in a module.
    struct SpirvInstruction
    {
            std::uint32_t opcode; /**< Numbers the operation. */
            std::uint32_t length; /**< Counts its words. */
            std::size_t position; /**< Numbers its first word. */
    };

    /// @brief Reads a SPIR-V module; the bytes outlive it.
    class SpirvInstructions final
    {
        public:
            /// @brief Counts the words before the first instruction.
            static constexpr std::size_t K_HEADER_WORDS = 5;

            /// @brief Counts the bytes of a word.
            static constexpr std::size_t K_WORD = 4;

            /// @brief Reads @p module, or returns nothing when it is no little-endian SPIR-V.
            [[nodiscard]] static std::optional<SpirvInstructions> read(std::string_view module);

            /// @brief Returns the instructions in their order.
            [[nodiscard]] const std::vector<SpirvInstruction>& list() const noexcept
            {
                return list_;
            }

            /// @brief Returns the word numbered @p index of @p instruction; the first holds the opcode.
            [[nodiscard]] std::uint32_t word(const SpirvInstruction& instruction,
                                             std::size_t index) const;

            /// @brief Returns the text that starts at the word numbered @p index of @p instruction.
            [[nodiscard]] std::string_view text(const SpirvInstruction& instruction,
                                                std::size_t index) const;

            /// @brief Returns the bytes of @p instruction.
            [[nodiscard]] std::string_view bytes(const SpirvInstruction& instruction) const;

        private:
            explicit SpirvInstructions(std::string_view module) noexcept;

            std::string_view module_;
            std::vector<SpirvInstruction> list_;
    };
} // namespace SushiSYCL::Compiler

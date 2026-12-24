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

#include "spirv_instructions.hpp"

namespace SushiSYCL::Compiler
{
    std::vector<std::string> spirv_kernels(const SpirvInstructions& instructions)
    {
        constexpr std::uint32_t K_ENTRY_POINT = 15;
        constexpr std::size_t K_NAME_WORD = 3;
        std::vector<std::string> names;
        for (const SpirvInstruction& instruction : instructions.list())
        {
            if (instruction.opcode == K_ENTRY_POINT)
            {
                names.emplace_back(instructions.text(instruction, K_NAME_WORD));
            }
        }
        return names;
    }
} // namespace SushiSYCL::Compiler

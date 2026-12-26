/**************************************************************************/
/* test_tool_lines.cpp                                                    */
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
 * @file test_tool_lines.cpp
 * @brief Tests the way from LLVM code to a SPIR-V module.
 * @author Mustafa Garip
 * @see tests/compiler/spirv_target/README.md
 */

#include <SushiSYCL/spirv_target/spirv_compiler.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../../memory_files.hpp"
#include "../../scripted_runner.hpp"

using SushiSYCL::Compiler::Command;
using SushiSYCL::Compiler::DeviceCode;
using SushiSYCL::Compiler::ProcessOutcome;
using SushiSYCL::Compiler::SpirvCompiler;
using SushiSYCL::DeviceImage::PayloadKind;

namespace
{
    /// @brief Returns @p words as bytes, the lowest byte of each first.
    std::string words_as_bytes(const std::vector<std::uint32_t>& words)
    {
        std::string bytes;
        for (const std::uint32_t word : words)
        {
            for (unsigned int shift = 0; shift < 32; shift += 8)
            {
                bytes += static_cast<char>(word >> shift & 0xFFU);
            }
        }
        return bytes;
    }

    /// @brief Returns a module with one capability and the entry points `fill` and `copy`.
    std::string two_kernels()
    {
        // A name fills whole words and ends with a zero byte: "fill" takes two.
        return words_as_bytes({0x07230203, 0x00010400, 0, 9, 0, 2U << 16U | 17, 6, 5U << 16U | 15,
                               6, 3, 0x6C6C6966, 0, 6U << 16U | 15, 6, 4, 0x79706F63, 0, 7});
    }

    /// @brief Appends the instruction @p opcode with @p operands and the text behind them.
    void append(std::vector<std::uint32_t>& words, std::uint32_t opcode,
                const std::vector<std::uint32_t>& operands, const std::string& text = {})
    {
        // A text ends with a zero byte and fills whole words.
        const std::size_t text_words = text.empty() ? 0 : text.size() / 4 + 1;
        words.push_back(static_cast<std::uint32_t>(1 + operands.size() + text_words) << 16U |
                        opcode);
        words.insert(words.end(), operands.begin(), operands.end());
        for (std::size_t word = 0; word < text_words; ++word)
        {
            std::uint32_t bits = 0;
            for (std::size_t byte = 0; byte < 4 && word * 4 + byte < text.size(); ++byte)
            {
                bits |=
                    static_cast<std::uint32_t>(static_cast<unsigned char>(text[word * 4 + byte]))
                    << byte * 8;
            }
            words.push_back(bits);
        }
    }

    /// @brief Returns a module whose kernel 3 calls the function 4, which names two sizes; the
    /// kernel 5 names none. With @p has_modes it is what the sizes turn into.
    std::string sized_kernels(bool has_modes)
    {
        const std::string prefix = "_ZN9SushiSYCL11TargetSpirv";
        std::vector<std::uint32_t> words{0x07230203, 0x00010400, 0, 20, 0};
        if (has_modes)
        {
            append(words, 17, {58});
        }
        append(words, 17, {6});
        append(words, 15, {6, 3}, "fill");
        append(words, 15, {6, 5}, "copy");
        if (has_modes)
        {
            append(words, 16, {3, 17, 32, 4, 1});
            append(words, 16, {3, 35, 16});
        }
        append(words, 5, {8}, prefix + "19required_group_sizeILj32ELj4ELj1EEEvv");
        append(words, 5, {9}, prefix + "23required_sub_group_sizeILj16EEEvv");
        append(words, 54, {1, 4, 0, 2});
        if (!has_modes)
        {
            append(words, 57, {1, 10, 8});
            append(words, 57, {1, 11, 9});
        }
        append(words, 54, {1, 3, 0, 2});
        append(words, 57, {1, 12, 4});
        append(words, 54, {1, 5, 0, 2});
        return words_as_bytes(words);
    }
} // namespace

/// @brief Finishes a pass that wrote `x.bc`.
class Small_SpirvCompiler : public testing::Test
{
    protected:
        /// @brief Finishes the pass of @p front_end; the translator writes `module_`.
        DeviceCode finish(const std::string& front_end = "C:\\llvm\\bin\\clang++.exe")
        {
            files_.files["x.bc"] = "BC";
            return SpirvCompiler().finish({"spir64", front_end, "x.bc", false}, runner_, files_);
        }

        std::string module_ = two_kernels(); /**< What the translator writes. */
        MemoryFiles files_;                  /**< Holds what the translator reads and writes. */

        /// @brief Writes the module where the line says.
        ScriptedRunner runner_{[this](const Command& command)
                               {
                                   files_.files[value_after(command, "-o")] = module_;
                                   return ProcessOutcome{0, {}};
                               }};
};

TEST_F(Small_SpirvCompiler, ReturnsTheModuleAndTheNamesOfItsEntryPoints)
{
    const DeviceCode code = finish();

    EXPECT_EQ(code.kernel_names, (std::vector<std::string>{"fill", "copy"}));
    ASSERT_EQ(code.blocks.size(), 1U);
    EXPECT_EQ(code.blocks[0].kind, (PayloadKind{'S', 'P', 'R', 'V'}));
    EXPECT_EQ(code.blocks[0].bytes, module_);
}

TEST_F(Small_SpirvCompiler, GivesAKernelTheSizesItNamesAndDropsTheCalls)
{
    module_ = sized_kernels(false);
    const DeviceCode code = finish();

    EXPECT_EQ(code.kernel_names, (std::vector<std::string>{"fill", "copy"}));
    ASSERT_EQ(code.blocks.size(), 1U);
    EXPECT_EQ(code.blocks[0].bytes, sized_kernels(true));
}

TEST_F(Small_SpirvCompiler, TakesTheTranslatorBesideTheFrontEnd)
{
    (void)finish();
    (void)finish("clang++");

    EXPECT_EQ(runner_.commands[0].program, "C:\\llvm\\bin\\llvm-spirv");
    EXPECT_EQ(runner_.commands[1].program, "llvm-spirv");
}

TEST_F(Small_SpirvCompiler, RefusesBytesThatAreNoModule)
{
    module_ = "text";
    EXPECT_NE(finish().problem.find("no SPIR-V module"), std::string::npos);
}

TEST_F(Small_SpirvCompiler, RefusesAModuleThatEndsInsideAnInstruction)
{
    module_.resize(module_.size() - 4);
    EXPECT_NE(finish().problem.find("no SPIR-V module"), std::string::npos);
}

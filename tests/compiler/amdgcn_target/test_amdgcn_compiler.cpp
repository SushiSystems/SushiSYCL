/**************************************************************************/
/* test_amdgcn_compiler.cpp                                               */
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
 * @file test_amdgcn_compiler.cpp
 * @brief Tests the front end's options for an AMD GPU and the way from LLVM code to a code object.
 * @author Mustafa Garip
 * @see tests/compiler/amdgcn_target/README.md
 */

#include <SushiSYCL/amdgcn_target/amdgcn_compiler.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "../memory_files.hpp"
#include "../scripted_runner.hpp"

using SushiSYCL::Compiler::AmdgcnCompiler;
using SushiSYCL::Compiler::Command;
using SushiSYCL::Compiler::DeviceCode;
using SushiSYCL::Compiler::PassOptions;
using SushiSYCL::Compiler::ProcessOutcome;
using SushiSYCL::DeviceImage::PayloadKind;

namespace
{
    /// @brief Writes @p value into @p size bytes of @p bytes at @p offset, the lowest byte first.
    void put(std::string& bytes, std::size_t offset, std::size_t size, std::uint64_t value)
    {
        for (std::size_t index = 0; index < size; ++index)
        {
            bytes[offset + index] = static_cast<char>(value >> (8 * index) & 0xFFU);
        }
    }

    /// @brief Returns an ELF file whose dynamic symbols are `fill`, `fill.kd` and `copy.kd`.
    std::string code_object()
    {
        constexpr std::size_t K_SECTIONS = 64;
        constexpr std::size_t K_SYMBOLS = K_SECTIONS + 2 * 64;
        constexpr std::size_t K_TEXTS = K_SYMBOLS + 3 * 24;
        constexpr std::string_view K_NAMES("\0fill\0fill.kd\0copy.kd\0", 22);
        std::string bytes(K_TEXTS, '\0');
        bytes.replace(0, 6,
                      "\x7f"
                      "ELF\x02\x01");
        put(bytes, 0x28, 8, K_SECTIONS);
        put(bytes, 0x3C, 2, 2);
        // Section 0 holds the symbols and names section 1, which holds their texts.
        put(bytes, K_SECTIONS + 0x04, 4, 11);
        put(bytes, K_SECTIONS + 0x18, 8, K_SYMBOLS);
        put(bytes, K_SECTIONS + 0x20, 8, 3 * 24);
        put(bytes, K_SECTIONS + 0x28, 4, 1);
        put(bytes, K_SECTIONS + 64 + 0x04, 4, 3);
        put(bytes, K_SECTIONS + 64 + 0x18, 8, K_TEXTS);
        put(bytes, K_SYMBOLS, 4, 1);
        put(bytes, K_SYMBOLS + 24, 4, 6);
        put(bytes, K_SYMBOLS + 48, 4, 14);
        return bytes + std::string(K_NAMES);
    }
} // namespace

/// @brief Finishes a pass that wrote `x.bc`.
class Small_AmdgcnCompiler : public testing::Test
{
    protected:
        /// @brief Finishes the pass for @p target; each tool writes `result_` and ends with
        /// `exit_code_`.
        DeviceCode finish(const std::string& target = "amd_gpu_gfx1036")
        {
            files_.files["x.bc"] = "BC";
            return AmdgcnCompiler("rocm").finish({target, "clang++", "x.bc", false}, runner_,
                                                 files_);
        }

        std::string result_ = code_object(); /**< What the tools write. */
        int exit_code_ = 0;                  /**< What the tools end with. */
        MemoryFiles files_;                  /**< Holds what the tools read and write. */

        /// @brief Writes the result where the line says.
        ScriptedRunner runner_{[this](const Command& command)
                               {
                                   files_.files[value_after(command, "-o")] = result_;
                                   return ProcessOutcome{exit_code_, {}};
                               }};
};

TEST_F(Small_AmdgcnCompiler, CompilesForTheNamedArchitectureInWavesOf32)
{
    const PassOptions options = AmdgcnCompiler("rocm").pass_options("amd_gpu_gfx1036", false);

    EXPECT_EQ(options.problem, "");
    EXPECT_EQ(options.output_action, "-emit-llvm-bc");
    EXPECT_TRUE(std::ranges::contains(options.arguments, "gfx1036"));
    EXPECT_TRUE(std::ranges::contains(options.arguments, "+wavefrontsize32"));
    EXPECT_TRUE(std::ranges::contains(options.arguments, "-mcode-object-version=5"));
}

TEST_F(Small_AmdgcnCompiler, RemovesCopiesOfStructsInTheFrontEndsPass)
{
    // The same option on the line of AMD's compiler, which runs later, removes none.
    const PassOptions options = AmdgcnCompiler("rocm").pass_options("amd_gpu_gfx1036", false);
    EXPECT_TRUE(std::ranges::contains(options.arguments, "-enable-memcpyopt-without-libcalls"));
}

TEST_F(Small_AmdgcnCompiler, GivesAGenericArchitectureTheVersionAndTheLibraryItNeeds)
{
    const PassOptions options =
        AmdgcnCompiler("rocm").pass_options("amd_gpu_gfx10-3-generic", false);
    EXPECT_TRUE(std::ranges::contains(options.arguments, "gfx10-3-generic"));
    EXPECT_TRUE(std::ranges::contains(options.arguments, "-mcode-object-version=6"));

    EXPECT_EQ(finish("amd_gpu_gfx10-3-generic").problem, "");
    EXPECT_TRUE(has_argument(runner_.commands[0], "-mcode-object-version=6"));
    EXPECT_TRUE(has_argument(runner_.commands[0],
                             "rocm/amdgcn/bitcode/oclc_isa_version_10-3-generic.bc"));
}

TEST_F(Small_AmdgcnCompiler, NamesTheSettingOfMissingTools)
{
    EXPECT_NE(
        AmdgcnCompiler("").pass_options("amd_gpu_gfx1036", false).problem.find("SY_AMD_TOOLS"),
        std::string::npos);
}

TEST_F(Small_AmdgcnCompiler, CompilesWithAmdsCompilerAndLinksWhatItWrote)
{
    (void)finish();

    ASSERT_EQ(runner_.commands.size(), 2U);
    EXPECT_EQ(runner_.commands[0].program, "rocm/bin/clang");
    EXPECT_TRUE(has_argument(runner_.commands[0], "-O3"));
    EXPECT_TRUE(has_argument(runner_.commands[0], "rocm/amdgcn/bitcode/oclc_isa_version_1036.bc"));
    EXPECT_EQ(runner_.commands[1].program, "rocm/bin/ld.lld");
    EXPECT_EQ(runner_.commands[1].arguments.back(), value_after(runner_.commands[0], "-o"));
}

TEST_F(Small_AmdgcnCompiler, LinksNoLibraryThatAHeaderOfTheHostNames)
{
    (void)finish();
    EXPECT_TRUE(has_argument(runner_.commands[1], "--no-dependent-libraries"));
}

TEST_F(Small_AmdgcnCompiler, ReturnsTheCodeObjectAndTheKernelsItDescribes)
{
    const DeviceCode code = finish();

    EXPECT_EQ(code.problem, "");
    EXPECT_EQ(code.kernel_names, (std::vector<std::string>{"fill", "copy"}));
    ASSERT_EQ(code.blocks.size(), 1U);
    EXPECT_EQ(code.blocks[0].kind, (PayloadKind{'H', 'S', 'A', 'C'}));
    EXPECT_EQ(code.blocks[0].bytes, result_);
}

TEST_F(Small_AmdgcnCompiler, RefusesACodeObjectThatEndsEarly)
{
    result_.resize(result_.size() - 10);
    EXPECT_NE(finish().problem.find("no code object"), std::string::npos);
}

TEST_F(Small_AmdgcnCompiler, StopsWhenAmdsCompilerRefusesTheCode)
{
    exit_code_ = 1;
    EXPECT_EQ(finish().exit_code, 1);
    EXPECT_EQ(runner_.commands.size(), 1U);
}

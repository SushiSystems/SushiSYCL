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
 * @brief Tests the front end's options for an NVIDIA GPU and the way from its code to a cubin.
 * @author Mustafa Garip
 * @see tests/compiler/nvptx_target/README.md
 */

#include <SushiSYCL/nvptx_target/nvptx_compiler.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "../../memory_files.hpp"
#include "../../scripted_runner.hpp"

using SushiSYCL::Compiler::Command;
using SushiSYCL::Compiler::DeviceCode;
using SushiSYCL::Compiler::NvptxCompiler;
using SushiSYCL::Compiler::PassOptions;
using SushiSYCL::Compiler::ProcessOutcome;
using SushiSYCL::DeviceImage::PayloadKind;

namespace
{
    /// @brief The form in which LLVM writes one kernel, one function and one launched size.
    constexpr const char* K_PTX = ".version 8.0\n"
                                  ".target sm_86\n"
                                  "// .entry in_a_comment(\n"
                                  ".visible .entry _ZTS4Fill(\n"
                                  "\t.param .align 8 .b8 _ZTS4Fill_param_0[16]\n"
                                  ")\n"
                                  ".func (.param .b32 result) helper(\n"
                                  ".weak .entry _ZTS4Copy()\n";

    /// @brief Returns whether @p options has @p argument.
    bool has_option(const PassOptions& options, const std::string& argument)
    {
        return std::ranges::contains(options.arguments, argument);
    }
} // namespace

/// @brief Finishes a pass that wrote `x.bc`.
class Small_NvptxCompiler : public testing::Test
{
    protected:
        /// @brief Finishes the pass for @p target; the front end's second run writes @p ptx.
        DeviceCode finish(const std::string& ptx, bool has_line_tables = false,
                          const std::string& target = "nvidia_gpu_sm_86")
        {
            ptx_ = ptx;
            return NvptxCompiler("tools").finish({target, "clang++", "x.bc", has_line_tables},
                                                 runner_, files_);
        }

        std::string ptx_;     /**< What the front end writes. */
        std::string refuses_; /**< Names the program that ends with 255; empty for none. */
        MemoryFiles files_;   /**< Holds the PTX and the cubin. */

        /// @brief Writes the PTX or the cubin where the line says.
        ScriptedRunner runner_{[this](const Command& command)
                               {
                                   files_.files[value_after(command, "-o")] =
                                       command.program == "clang++" ? ptx_ : "cubin";
                                   return ProcessOutcome{command.program == refuses_ ? 255 : 0, {}};
                               }};
};

TEST_F(Small_NvptxCompiler, CompilesForTheNamedArchitectureAtFullSpeed)
{
    const PassOptions options = NvptxCompiler("tools").pass_options("nvidia_gpu_sm_86", false);

    EXPECT_EQ(options.problem, "");
    EXPECT_TRUE(has_option(options, "sm_86"));
    EXPECT_TRUE(has_option(options, "+ptx80"));
    EXPECT_TRUE(has_option(options, "-O3"));
    EXPECT_TRUE(has_option(options, "-D__SYCL_CUDA_ARCH__=860"));
    EXPECT_TRUE(has_option(options, "tools/nvvm/libdevice/libdevice.10.bc"));
}

TEST_F(Small_NvptxCompiler, LeavesScalarsUnpacked)
{
    EXPECT_FALSE(has_option(NvptxCompiler("tools").pass_options("nvidia_gpu_sm_86", false),
                            "-vectorize-slp"));
}

TEST_F(Small_NvptxCompiler, TakesTheFirstPtxVersionThatKnowsANewerArchitecture)
{
    EXPECT_TRUE(
        has_option(NvptxCompiler("tools").pass_options("nvidia_gpu_sm_120", false), "+ptx87"));
}

TEST_F(Small_NvptxCompiler, OptimisesTheCodeOfThePassAgainForTheSameArchitecture)
{
    (void)finish(K_PTX);

    ASSERT_EQ(runner_.commands.size(), 2U);
    const Command& line = runner_.commands[0];
    EXPECT_EQ(line.program, "clang++");
    EXPECT_EQ(line.arguments.front(), "-cc1");
    EXPECT_EQ(value_after(line, "-target-cpu"), "sm_86");
    EXPECT_EQ(value_after(line, "-target-feature"), "+ptx80");
    EXPECT_TRUE(has_argument(line, "-O1"));
    EXPECT_EQ(value_after(line, "-x"), "ir");
    EXPECT_EQ(line.arguments.back(), "x.bc");
}

TEST_F(Small_NvptxCompiler, NamesTheFilesOfItsLinesInOneString)
{
    (void)finish(".version 8.0\n");
    (void)finish(".version 8.0\n", true);

    constexpr const char* K_ONE_STRING = "-fno-dwarf-directory-asm";
    EXPECT_FALSE(has_argument(runner_.commands[0], K_ONE_STRING));
    EXPECT_TRUE(has_argument(runner_.commands[1], K_ONE_STRING));
}

TEST_F(Small_NvptxCompiler, NamesTheSettingOfMissingTools)
{
    EXPECT_NE(
        NvptxCompiler("").pass_options("nvidia_gpu_sm_86", false).problem.find("SY_NVIDIA_TOOLS"),
        std::string::npos);
}

TEST_F(Small_NvptxCompiler, ReturnsTheCubinBeforeThePtxAndTheNamesOfTheEntries)
{
    const DeviceCode code = finish(K_PTX);

    EXPECT_EQ(code.kernel_names, (std::vector<std::string>{"_ZTS4Fill", "_ZTS4Copy"}));
    ASSERT_EQ(code.blocks.size(), 2U);
    EXPECT_EQ(code.blocks[0].kind, (PayloadKind{'C', 'U', 'B', 'N'}));
    EXPECT_EQ(code.blocks[0].bytes, "cubin");
    EXPECT_EQ(code.blocks[1].kind, (PayloadKind{'P', 'T', 'X', ' '}));
    EXPECT_EQ(code.blocks[1].bytes, K_PTX);
}

TEST_F(Small_NvptxCompiler, WritesTheGroupSizeAnEntryNamesBeforeItsBody)
{
    const std::string sized = "// sushisycl.required_group_size 32 4 1\n";
    const DeviceCode code = finish(".visible .entry _ZTS4Fill(\n)\n{\n\t" + sized + "\t" + sized +
                                   "\tret;\n}\n.func helper()\n{\n\t" + sized +
                                   "}\n.weak .entry _ZTS4Copy()\n{\n\tret;\n}\n");

    const std::string expected = ".visible .entry _ZTS4Fill(\n)\n.reqntid 32, 4, 1\n{\n\t" + sized +
                                 "\t" + sized + "\tret;\n}\n.func helper()\n{\n\t" + sized +
                                 "}\n.weak .entry _ZTS4Copy()\n{\n\tret;\n}\n";
    ASSERT_EQ(code.blocks.size(), 2U);
    EXPECT_EQ(code.blocks[1].bytes, expected);
    EXPECT_EQ(files_.text("x.bc.ptx"), expected);
}

TEST_F(Small_NvptxCompiler, AsksPtxasForLinesOnlyWhenTheCodeHasThem)
{
    (void)finish(K_PTX);
    (void)finish(K_PTX, true);

    EXPECT_EQ(runner_.commands[1].program, "tools/bin/ptxas");
    EXPECT_FALSE(has_argument(runner_.commands[1], "-lineinfo"));
    EXPECT_TRUE(has_argument(runner_.commands[3], "-lineinfo"));
}

TEST_F(Small_NvptxCompiler, GivesPtxasTheNamesATooLongPathOpensBy)
{
    files_.prefix_for_tools = "long:";
    (void)finish(K_PTX);

    EXPECT_EQ(value_after(runner_.commands[1], "-o"), "long:x.bc.cubin");
    EXPECT_EQ(runner_.commands[1].arguments.back(), "long:x.bc.ptx");
}

TEST_F(Small_NvptxCompiler, LeavesThePtxOfAGenericTargetToTheDriver)
{
    const DeviceCode code = finish(K_PTX, false, "nvidia_gpu_sm_86-generic");

    EXPECT_EQ(runner_.commands.size(), 1U);
    EXPECT_EQ(code.kernel_names, (std::vector<std::string>{"_ZTS4Fill", "_ZTS4Copy"}));
    ASSERT_EQ(code.blocks.size(), 1U);
    EXPECT_EQ(code.blocks[0].kind, (PayloadKind{'P', 'T', 'X', ' '}));
    EXPECT_EQ(code.blocks[0].bytes, K_PTX);
}

TEST_F(Small_NvptxCompiler, CompilesAGenericTargetWithTheOptionsOfItsArchitecture)
{
    const NvptxCompiler compiler("tools");
    EXPECT_EQ(compiler.pass_options("nvidia_gpu_sm_86-generic", false).arguments,
              compiler.pass_options("nvidia_gpu_sm_86", false).arguments);
}

TEST_F(Small_NvptxCompiler, StartsNoPtxasForCodeWithoutAKernel)
{
    EXPECT_TRUE(finish(".version 8.0\n").kernel_names.empty());
    EXPECT_EQ(runner_.commands.size(), 1U);
}

TEST_F(Small_NvptxCompiler, HandsOnTheExitCodeOfPtxas)
{
    refuses_ = "tools/bin/ptxas";
    EXPECT_EQ(finish(K_PTX).exit_code, 255);
}

TEST_F(Small_NvptxCompiler, StopsWithTheExitCodeOfTheFrontEndsSecondRun)
{
    refuses_ = "clang++";
    EXPECT_EQ(finish(K_PTX).exit_code, 255);
    EXPECT_EQ(runner_.commands.size(), 1U);
}

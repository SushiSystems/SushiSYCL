/**************************************************************************/
/* test_loop_ends.cpp                                                     */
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
 * @file test_loop_ends.cpp
 * @brief Tests how the last comparison of a loop reaches ptxas.
 * @author Mustafa Garip
 * @see tests/compiler/nvptx_target/README.md
 */

#include <SushiSYCL/nvptx_target/nvptx_compiler.hpp>

#include <gtest/gtest.h>

#include <ostream>
#include <string>

#include "../../memory_files.hpp"
#include "../../scripted_runner.hpp"

using SushiSYCL::Compiler::Command;
using SushiSYCL::Compiler::DeviceCode;
using SushiSYCL::Compiler::NvptxCompiler;
using SushiSYCL::Compiler::ProcessOutcome;

namespace
{
    /// @brief Holds the end of a function as LLVM writes it and as `ptxas` gets it.
    struct LoopEnd
    {
            const char* name;     /**< Names the case. */
            const char* written;  /**< What the front end writes after the label `$L__BB0_1`. */
            const char* expected; /**< What follows the label for `ptxas`. */
    };

    /// @brief Prints the name of @p end as the parameter of a test.
    void PrintTo(const LoopEnd& end, std::ostream* stream)
    {
        *stream << end.name;
    }

    /// @brief Returns a kernel whose only loop starts at `$L__BB0_1` and goes on with @p end.
    std::string kernel_with(const char* end)
    {
        return std::string(".visible .entry run()\n{\n\tmov.b64 \t%rd1, 8;\n$L__BB0_1:\n") + end +
               "$L__BB0_2:\n\tret;\n}\n";
    }

    constexpr LoopEnd K_LOOP_ENDS[] = {
        {"TurnsABranchTakenWhenTheNumbersDiffer",
         "\tsetp.eq.b64 \t%p1, %rd1, %rd2;\n\t@!%p1 bra \t$L__BB0_1;\n",
         "\tsetp.ne.b64 \t%p1, %rd1, %rd2;\n\t@%p1 bra \t$L__BB0_1;\n"},
        {"TurnsAndSignsAComparisonWithZero",
         "\tsetp.eq.b32 \t%p1, %r1, 0;\n\t@!%p1 bra \t$L__BB0_1;\n",
         "\tsetp.ne.s32 \t%p1, %r1, 0;\n\t@%p1 bra \t$L__BB0_1;\n"},
        {"SignsAComparisonWithZeroThatNeedsNoTurn",
         "\tsetp.ne.b64 \t%p1, %rd1, 0;\n\t@%p1 bra \t$L__BB0_1;\n",
         "\tsetp.ne.s64 \t%p1, %rd1, 0;\n\t@%p1 bra \t$L__BB0_1;\n"},
        {"FindsTheComparisonBeforeOtherLines",
         "\tsetp.eq.b64 \t%p1, %rd1, %rd2;\n\tadd.s64 \t%rd3, %rd3, 4;\n\t@!%p1 bra "
         "\t$L__BB0_1;\n",
         "\tsetp.ne.b64 \t%p1, %rd1, %rd2;\n\tadd.s64 \t%rd3, %rd3, 4;\n\t@%p1 bra "
         "\t$L__BB0_1;\n"},
        {"KeepsAComparisonOfTwoRegistersThatNeedsNoTurn",
         "\tsetp.ne.b64 \t%p1, %rd1, %rd2;\n\t@%p1 bra \t$L__BB0_1;\n",
         "\tsetp.ne.b64 \t%p1, %rd1, %rd2;\n\t@%p1 bra \t$L__BB0_1;\n"},
        {"KeepsAPredicateAnotherLineReads",
         "\tsetp.eq.b64 \t%p1, %rd1, 0;\n\tselp.b32 \t%r1, 1, 0, %p1;\n\t@!%p1 bra "
         "\t$L__BB0_1;\n",
         "\tsetp.eq.b64 \t%p1, %rd1, 0;\n\tselp.b32 \t%r1, 1, 0, %p1;\n\t@!%p1 bra "
         "\t$L__BB0_1;\n"},
        {"TurnsBesideAPredicateWithALongerNumber",
         "\tsetp.lt.f32 \t%p10, %f1, %f2;\n\tsetp.eq.b64 \t%p1, %rd1, %rd2;\n\t@!%p1 bra "
         "\t$L__BB0_1;\n",
         "\tsetp.lt.f32 \t%p10, %f1, %f2;\n\tsetp.ne.b64 \t%p1, %rd1, %rd2;\n\t@%p1 bra "
         "\t$L__BB0_1;\n"},
        {"KeepsALoopThatGoesOnWhileTheNumbersAreEqual",
         "\tsetp.eq.b64 \t%p1, %rd1, 0;\n\t@%p1 bra \t$L__BB0_1;\n",
         "\tsetp.eq.b64 \t%p1, %rd1, 0;\n\t@%p1 bra \t$L__BB0_1;\n"},
        {"KeepsAnOrderedComparison",
         "\tsetp.lt.u64 \t%p1, %rd1, 9;\n\t@%p1 bra \t$L__BB0_1;\n",
         "\tsetp.lt.u64 \t%p1, %rd1, 9;\n\t@%p1 bra \t$L__BB0_1;\n"},
        {"KeepsABranchToALaterBlock",
         "\tsetp.eq.b64 \t%p1, %rd1, 0;\n\t@!%p1 bra \t$L__BB0_2;\n",
         "\tsetp.eq.b64 \t%p1, %rd1, 0;\n\t@!%p1 bra \t$L__BB0_2;\n"},
    };
} // namespace

/// @brief Finishes a pass whose PTX holds one loop.
class Small_NvptxLoopEnd : public testing::TestWithParam<LoopEnd>
{
};

TEST_P(Small_NvptxLoopEnd, ReachesPtxasAsItUnrollsIt)
{
    MemoryFiles files;
    ScriptedRunner runner(
        [&files](const Command& command)
        {
            files.files[value_after(command, "-o")] =
                command.program == "clang++" ? kernel_with(GetParam().written) : "cubin";
            return ProcessOutcome{};
        });

    const DeviceCode code = NvptxCompiler("tools").finish(
        {"nvidia_gpu_sm_86", "clang++", "x.bc", false}, runner, files);

    ASSERT_EQ(code.blocks.size(), 2U);
    EXPECT_EQ(code.blocks[1].bytes, kernel_with(GetParam().expected));
    EXPECT_EQ(files.text("x.bc.ptx"), kernel_with(GetParam().expected));
}

INSTANTIATE_TEST_SUITE_P(EveryForm, Small_NvptxLoopEnd, testing::ValuesIn(K_LOOP_ENDS),
                         [](const testing::TestParamInfo<LoopEnd>& info)
                         {
                             return std::string(info.param.name);
                         });

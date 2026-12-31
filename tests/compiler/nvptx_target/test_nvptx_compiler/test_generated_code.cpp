/**************************************************************************/
/* test_generated_code.cpp                                                */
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
 * @file test_generated_code.cpp
 * @brief Tests the PTX a front end writes under the options for an NVIDIA GPU.
 * @author Mustafa Garip
 * @see tests/compiler/nvptx_target/README.md
 */

#include <SushiSYCL/nvptx_target/nvptx_compiler.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <regex>
#include <string>

#include "../../generated_code.hpp"
#include "../../kernel_sources.hpp"

/// @brief Compiles to PTX for a GeForce RTX 30, without `ptxas` and NVIDIA's math functions.
class Medium_NvptxCode : public GeneratedCodeTest
{
    protected:
        Medium_NvptxCode() : GeneratedCodeTest(SY_KERNEL_FRONT_END)
        {
        }

        /// @brief Returns the PTX of @p source.
        GeneratedCode ptx_of(const std::string& source)
        {
            return finished_code_of(source, SushiSYCL::Compiler::NvptxCompiler(""),
                                    "nvidia_gpu_sm_86-generic",
                                    {"[[clang::nvptx_kernel]]", "__nvvm_read_ptx_sreg_tid_x()"});
        }
};

TEST_F(Medium_NvptxCode, KeepsAFieldTheKernelPicksAtRunTimeInRegisters)
{
    const GeneratedCode ptx = ptx_of(K_FIELD_BY_CAPTURE);

    ASSERT_EQ(ptx.problem, "");
    EXPECT_NE(ptx.text.find(".entry _Z3run6Kernel("), std::string::npos);
    EXPECT_EQ(ptx.text.find("__local_depot"), std::string::npos);
}

TEST_F(Medium_NvptxCode, CopiesNoCapturesForALongMemberFunction)
{
    const GeneratedCode ptx = ptx_of(K_LONG_MEMBER);

    ASSERT_EQ(ptx.problem, "");
    EXPECT_NE(ptx.text.find(".entry _Z3run6Kernel("), std::string::npos);
    EXPECT_EQ(ptx.text.find("__local_depot"), std::string::npos);
}

TEST_F(Medium_NvptxCode, EndsALoopWithABranchToItsStart)
{
    const GeneratedCode ptx = ptx_of(K_ADDRESS_BY_CAPTURE);

    ASSERT_EQ(ptx.problem, "");
    const std::size_t header = ptx.text.find("Inner Loop Header");
    ASSERT_NE(header, std::string::npos);
    const std::size_t start = ptx.text.rfind("$L__BB", header);
    const std::string label = ptx.text.substr(start, ptx.text.find(':', start) - start);
    EXPECT_NE(ptx.text.find("bra \t" + label + ";", header), std::string::npos) << label;
}

TEST_F(Medium_NvptxCode, StepsThroughTwoArraysWithoutAnAddressForEachLoad)
{
    const GeneratedCode ptx = ptx_of(K_TWO_STRIDES);

    ASSERT_EQ(ptx.problem, "");
    // The last loop is the unrolled one; the one before it runs the turns left over.
    const std::string loop = ptx.text.substr(ptx.text.rfind("Inner Loop Header"));
    const std::regex advance(R"(add\.s64\s+(%rd\d+), \1,)");
    const auto advances = std::distance(std::sregex_iterator(loop.begin(), loop.end(), advance),
                                        std::sregex_iterator());
    EXPECT_LE(advances, 3) << "one per array and the counter:\n" << loop;
}

TEST_F(Medium_NvptxCode, CountsTheTurnsOfAnUnrolledLoopDownToZero)
{
    const GeneratedCode ptx = ptx_of(K_SUM);

    ASSERT_EQ(ptx.problem, "");
    const std::regex unrolled(R"(add\.s64\s+(%rd\d+), \1, -8;[^$]*)"
                              R"(setp\.ne\.s64\s+(%p\d+), \1, 0;\s+@\2 bra)");
    EXPECT_TRUE(std::regex_search(ptx.text, unrolled)) << ptx.text;
}

TEST_F(Medium_NvptxCode, RoundsADivisionAsIeeeAsksAndKeepsDenormals)
{
    const GeneratedCode ptx = ptx_of(K_DIVISION);

    ASSERT_EQ(ptx.problem, "");
    EXPECT_NE(ptx.text.find("div.rn.f32"), std::string::npos);
    EXPECT_EQ(ptx.text.find(".ftz"), std::string::npos);
}

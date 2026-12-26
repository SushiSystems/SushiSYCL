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
 * @brief Tests the LLVM code a front end writes under the options for SPIR-V.
 * @author Mustafa Garip
 * @see tests/compiler/spirv_target/README.md
 */

#include <SushiSYCL/spirv_target/spirv_compiler.hpp>

#include <gtest/gtest.h>

#include <string>

#include "../../generated_code.hpp"
#include "../../kernel_sources.hpp"

/// @brief Compiles for SPIR-V up to the code `llvm-spirv` reads.
class Medium_SpirvCode : public GeneratedCodeTest
{
    protected:
        Medium_SpirvCode() : GeneratedCodeTest(SY_KERNEL_FRONT_END)
        {
        }
};

TEST_F(Medium_SpirvCode, PutsALongMemberFunctionIntoTheKernel)
{
    const GeneratedCode code =
        code_of(std::string("int item();") + K_LONG_MEMBER,
                SushiSYCL::Compiler::SpirvCompiler().pass_options("spir64", false), "-emit-llvm",
                {"", "item()"});

    ASSERT_EQ(code.problem, "");
    EXPECT_NE(code.text.find("@_Z3run6Kernel("), std::string::npos);
    EXPECT_EQ(code.text.find("@_ZNK6Kernel5stageEi("), std::string::npos);
}

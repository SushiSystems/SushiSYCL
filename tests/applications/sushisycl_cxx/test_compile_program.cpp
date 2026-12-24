/**************************************************************************/
/* test_compile_program.cpp                                               */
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
 * @file test_compile_program.cpp
 * @brief Tests that `sushisycl++` knows its targets, prints one line for a refusal and exits with 1.
 * @author Mustafa Garip
 * @see tests/applications/sushisycl_cxx/README.md
 */

#include "compile_program.hpp"

#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <string_view>

using SushiSYCL::Compiler::compile_program;

namespace
{
    /// @brief Returns no value for any environment variable.
    std::string no_variable(const char*)
    {
        return {};
    }
} // namespace

TEST(Small_CompileProgram, PrintsOneLineAndFailsForAnUnknownTarget)
{
    std::ostringstream errors;

    const int exit_code =
        compile_program({"-fsycl", "-fsycl-targets=moon", "-c", "a.cpp"}, "", no_variable, errors);

    EXPECT_EQ(exit_code, 1);
    EXPECT_EQ(errors.str(), "sushisycl++: error: unknown target 'moon'; the targets are: host, "
                            "nvidia_gpu_sm_<NN>, amd_gpu_gfx<NNNN>, spir64\n");
}

TEST(Medium_CompileProgram, NamesAFrontEndThatDoesNotExist)
{
    std::ostringstream errors;

    const int exit_code =
        compile_program({"-fsycl", "-fsycl-targets=host", "-c", "a.cpp"}, "",
                        [](std::string_view name)
                        {
                            return std::string(
                                name == "SY_FRONT_END" ? "sushisycl-no-such-clang++" : "");
                        },
                        errors);

    EXPECT_EQ(exit_code, 1);
    EXPECT_NE(errors.str().find("cannot start 'sushisycl-no-such-clang++'"), std::string::npos);
}

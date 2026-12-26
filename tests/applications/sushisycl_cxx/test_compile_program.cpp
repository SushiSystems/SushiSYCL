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
 * @brief Tests that `sushisycl++` knows its targets and refuses with one line and exit code 1.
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
    std::ostringstream output;
    std::ostringstream errors;

    const int exit_code = compile_program(
        {"--front-end", "clang++", "-fsycl", "-fsycl-targets=moon", "-c", "a.cpp"}, "",
        no_variable, output, errors);

    EXPECT_EQ(exit_code, 1);
    EXPECT_EQ(errors.str(), "sushisycl++: error: unknown target 'moon'; the targets are: host, "
                            "nvidia_gpu_sm_<NN>, nvidia_gpu_sm_<NN>-generic, amd_gpu_gfx<NNNN>, "
                            "amd_gpu_gfx<N>-generic, spir64, this-machine, any-machine\n");
}

TEST(Small_CompileProgram, PrintsEveryPortableTargetForAnyMachine)
{
    std::ostringstream output;
    std::ostringstream errors;

    const int exit_code =
        compile_program({"--expand-targets", "any-machine"}, "", no_variable, output, errors);

    EXPECT_EQ(exit_code, 0);
    EXPECT_EQ(output.str(), "host\n"
                            "nvidia_gpu_sm_75-generic\n"
                            "amd_gpu_gfx10-1-generic\n"
                            "amd_gpu_gfx10-3-generic\n"
                            "amd_gpu_gfx11-generic\n"
                            "amd_gpu_gfx12-generic\n"
                            "spir64\n");
    EXPECT_EQ(errors.str(), "");
}

TEST(Medium_CompileProgram, NamesTheFolderWhosePluginsAreMissing)
{
    std::ostringstream output;
    std::ostringstream errors;

    const int exit_code = compile_program(
        {"--expand-targets", "this-machine"}, "",
        [](std::string_view name)
        {
            return std::string(name == "SY_PLUGINS" ? "/sushisycl-no-such-folder" : "");
        },
        output, errors);

    EXPECT_EQ(exit_code, 0);
    EXPECT_EQ(output.str(), "host\n");
    EXPECT_NE(errors.str().find("sushisycl-no-such-folder"), std::string::npos) << errors.str();
}

TEST(Medium_CompileProgram, AsksThePluginsOfTheRuntimeForThisMachine)
{
    std::ostringstream output;
    std::ostringstream errors;

    const int exit_code = compile_program(
        {"--expand-targets", "this-machine"}, "",
        [](std::string_view name)
        {
            return std::string(name == "SY_PLUGINS" ? SY_PLUGIN_FOLDER : "");
        },
        output, errors);

    EXPECT_EQ(exit_code, 0);
    EXPECT_TRUE(output.str().starts_with("host\n")) << output.str();
    EXPECT_EQ(errors.str().find("cannot read the plugin folder"), std::string::npos)
        << errors.str();
}

TEST(Medium_CompileProgram, NamesAFrontEndThatDoesNotExist)
{
    std::ostringstream output;
    std::ostringstream errors;

    const int exit_code = compile_program(
        {"-fsycl", "-fsycl-targets=host", "-c", "a.cpp"}, "",
        [](std::string_view name)
        {
            return std::string(name == "SY_FRONT_END" ? "sushisycl-no-such-clang++" : "");
        },
        output, errors);

    EXPECT_EQ(exit_code, 1);
    EXPECT_NE(errors.str().find("cannot start 'sushisycl-no-such-clang++'"), std::string::npos);
}

/**************************************************************************/
/* test_device_tool.cpp                                                   */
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
 * @file test_device_tool.cpp
 * @brief Tests what the run of a target's tool comes to.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/device_tool.hpp>

#include <gtest/gtest.h>

#include "../memory_files.hpp"
#include "../scripted_runner.hpp"

using SushiSYCL::Compiler::Command;
using SushiSYCL::Compiler::ProcessOutcome;
using SushiSYCL::Compiler::run_tool;
using SushiSYCL::Compiler::stopped_by;
using SushiSYCL::Compiler::ToolOutput;

namespace
{
    /// @brief Runs a tool that ends with @p outcome and leaves the file `out`.
    ToolOutput run_with(const ProcessOutcome& outcome)
    {
        MemoryFiles files;
        files.files["out"] = "code";
        ScriptedRunner runner(
            [&](const Command&)
            {
                return outcome;
            });
        return run_tool({"tool", {}, false}, "out", runner, files);
    }
} // namespace

TEST(Small_DeviceTool, ReturnsTheFileTheToolWrote)
{
    const ToolOutput output = run_with({0, {}});
    EXPECT_TRUE(output.is_ready());
    EXPECT_EQ(output.bytes, "code");
}

TEST(Small_DeviceTool, HandsOnTheExitCodeOfAToolThatRefusedItsInput)
{
    const ToolOutput output = run_with({7, {}});
    EXPECT_FALSE(output.is_ready());
    EXPECT_EQ(stopped_by(output).exit_code, 7);
    EXPECT_EQ(stopped_by(output).problem, "");
}

TEST(Small_DeviceTool, NamesAToolThatDidNotStart)
{
    EXPECT_EQ(stopped_by(run_with({0, "no such file"})).problem,
              "cannot start 'tool': no such file");
}

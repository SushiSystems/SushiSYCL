/**************************************************************************/
/* test_running_program.cpp                                               */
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
 * @file test_running_program.cpp
 * @brief Tests programs that run beside the one that started them.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/system_process_runner.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <string>

#include <SushiSYCL/driver/system_file_store.hpp>

using SushiSYCL::Compiler::ProcessOutcome;
using SushiSYCL::Compiler::StartedRun;
using SushiSYCL::Compiler::SystemFileStore;
using SushiSYCL::Compiler::SystemProcessRunner;

/// @brief Starts the argument writer with files in a folder of the test.
class Medium_RunningProgram : public testing::Test
{
    protected:
        /// @brief Names the folder after the test, so that two tests never share one.
        Medium_RunningProgram()
            : folder_(testing::TempDir() + "sushisycl_running_" +
                      testing::UnitTest::GetInstance()->current_test_info()->name())
        {
            EXPECT_TRUE(files_.create_folder(folder_));
        }

        ~Medium_RunningProgram() override
        {
            files_.remove_folder(folder_);
        }

        std::string folder_;         /**< The folder of the test. */
        SystemFileStore files_;      /**< Reaches its files. */
        SystemProcessRunner runner_; /**< The runner under test. */
};

TEST_F(Medium_RunningProgram, ReturnsItsExitCodeAndWritesItsErrorsToTheFile)
{
    const StartedRun started = runner_.start(
        {SY_ARGUMENT_WRITER, {folder_ + "/words", "7", "a word"}, true}, folder_ + "/errors");
    ASSERT_NE(started.program, nullptr) << started.problem;

    const ProcessOutcome outcome = started.program->wait();

    EXPECT_EQ(outcome.problem, "");
    EXPECT_EQ(outcome.exit_code, 7);
    EXPECT_EQ(files_.read(folder_ + "/errors"), "wrote 1 argument(s)");
}

TEST_F(Medium_RunningProgram, EndsWhenNobodyWaitsForIt)
{
    using Clock = std::chrono::steady_clock;
    const Clock::time_point start = Clock::now();
    {
        const StartedRun started =
            runner_.start({SY_ARGUMENT_WRITER, {folder_ + "/words", "late"}, true},
                          folder_ + "/errors");
        ASSERT_NE(started.program, nullptr) << started.problem;
    }
    EXPECT_LT(Clock::now() - start, std::chrono::seconds(10));
}

TEST_F(Medium_RunningProgram, SaysWhyItDidNotStart)
{
    const StartedRun started =
        runner_.start({folder_ + "/no-such-program", {}, false}, folder_ + "/errors");

    EXPECT_EQ(started.program, nullptr);
    EXPECT_NE(started.problem, "");
}

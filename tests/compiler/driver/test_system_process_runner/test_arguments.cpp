/**************************************************************************/
/* test_arguments.cpp                                                     */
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
 * @file test_arguments.cpp
 * @brief Tests that a started program gets its arguments as they were written, however long.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/system_process_runner.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <SushiSYCL/driver/system_file_store.hpp>

using SushiSYCL::Compiler::CapturedRun;
using SushiSYCL::Compiler::Command;
using SushiSYCL::Compiler::ProcessOutcome;
using SushiSYCL::Compiler::SystemFileStore;
using SushiSYCL::Compiler::SystemProcessRunner;

/// @brief Starts the argument writer and reads what it wrote.
class Medium_SystemProcessRunner : public testing::Test
{
    protected:
        /// @brief Names the file after the test, so that two tests never share one.
        Medium_SystemProcessRunner()
            : path_(testing::TempDir() + "sushisycl_" +
                    testing::UnitTest::GetInstance()->current_test_info()->name() + ".txt")
        {
        }

        ~Medium_SystemProcessRunner() override
        {
            std::filesystem::remove(path_);
        }

        /// @brief Returns the command that writes @p words and exits with @p exit_code.
        Command writer(const std::vector<std::string>& words, int exit_code = 0) const
        {
            Command command{SY_ARGUMENT_WRITER, {path_, std::to_string(exit_code)}, true};
            command.arguments.insert(command.arguments.end(), words.begin(), words.end());
            return command;
        }

        /// @brief Returns @p words as the writer writes them.
        static std::string written(const std::vector<std::string>& words)
        {
            std::string text;
            for (const std::string& word : words)
            {
                text += word + '\0';
            }
            return text;
        }

        std::string path_;           /**< The file the writer fills. */
        SystemProcessRunner runner_; /**< The runner under test. */
};

TEST_F(Medium_SystemProcessRunner, PassesEveryArgumentAsItIsWritten)
{
    const std::vector<std::string> words{"",       "a b",       R"(say "hi")", R"(C:\folder name\)",
                                         R"(\\")", R"(a\\b\")", "%PATH%",      "two\nlines",
                                         "ş 漢",   "$HOME",     "*",           "a\tb"};

    const ProcessOutcome outcome = runner_.run(writer(words));

    EXPECT_EQ(outcome.problem, "");
    EXPECT_EQ(SystemFileStore().read(path_), written(words));
}

TEST_F(Medium_SystemProcessRunner, ReturnsTheExitCodeOfTheProgram)
{
    EXPECT_EQ(runner_.run(writer({}, 7)).exit_code, 7);
}

TEST_F(Medium_SystemProcessRunner, CapturesWhatAProgramWritesToItsStandardError)
{
    const CapturedRun run = runner_.capture(writer({"a word"}, 7));

    EXPECT_EQ(run.outcome.problem, "");
    EXPECT_EQ(run.outcome.exit_code, 7);
    EXPECT_EQ(run.errors, "wrote 1 argument(s)");
}

TEST_F(Medium_SystemProcessRunner, SaysWhyAProgramDidNotStart)
{
    EXPECT_NE(runner_.run({"sushisycl-no-such-program", {}, false}).problem, "");
}

TEST_F(Medium_SystemProcessRunner, PassesALineLongerThanWindowsTakes)
{
    const std::vector<std::string> words(2000, R"(-DNAME="a long value")");

    const ProcessOutcome outcome = runner_.run(writer(words));

    EXPECT_EQ(outcome.problem, "");
    EXPECT_EQ(SystemFileStore().read(path_), written(words));
}

TEST_F(Medium_SystemProcessRunner, RunsALongLineWholeOrSaysThatItDidNot)
{
    const std::vector<std::string> words(2000, "-DNAME=a-long-value-here");
    Command command = writer(words);
    command.reads_response_files = false;

    const ProcessOutcome outcome = runner_.run(command);

    const std::optional<std::string> text = SystemFileStore().read(path_);
    EXPECT_EQ(outcome.problem.empty(), text == written(words));
    EXPECT_EQ(outcome.problem.empty(), text.has_value());
}

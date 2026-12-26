/**************************************************************************/
/* test_compile_driver.cpp                                                */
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
 * @file test_compile_driver.cpp
 * @brief Tests which command the driver starts for a line, and which lines it refuses.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/compile_driver.hpp>

#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SushiSYCL/driver/device_target.hpp>
#include <SushiSYCL/driver/process_runner.hpp>
#include <SushiSYCL/driver/target_table.hpp>

#include "../listed_devices.hpp"
#include "../memory_files.hpp"
#include "../scripted_runner.hpp"

using namespace SushiSYCL::Compiler;

using Line = std::vector<std::string>;

/// @brief A target with one name and one macro.
class NamedTarget final : public DeviceTarget
{
    public:
        /// @brief Takes the name and the macro, both literals.
        NamedTarget(std::string_view name, std::string_view macro) : name_(name), macro_(macro)
        {
        }

        std::string_view spelling() const noexcept override
        {
            return name_;
        }

        bool claims(std::string_view name) const noexcept override
        {
            return name == name_;
        }

        std::vector<std::string> portable_names() const override
        {
            return {std::string(name_)};
        }

        std::vector<std::string> names_on(const std::vector<MachineDevice>&) const override
        {
            return {std::string(name_)};
        }

        std::vector<std::string> host_pass_macros() const override
        {
            return {std::string(macro_)};
        }

        const DeviceCompiler* device_compiler() const noexcept override
        {
            return nullptr;
        }

    private:
        std::string_view name_;  /**< The name it claims. */
        std::string_view macro_; /**< The macro it asks for. */
};

/// @brief Runs lines through a driver with the targets `one` and `two`.
class Small_CompileDriver : public testing::Test
{
    protected:
        /// @brief Returns the outcome of @p line; `flags.rsp` holds `-fsycl -fsycl-targets=one`.
        CompileOutcome compile(const Line& line, const std::string& default_front_end = "")
        {
            files_.files["flags.rsp"] = "-fsycl -fsycl-targets=one";
            return CompileDriver(targets_, runner_, files_).run(line, default_front_end);
        }

        /// @brief Returns the one command the driver started, or an empty one.
        Command started() const
        {
            return runner_.commands.size() == 1 ? runner_.commands.front() : Command{};
        }

        /// @brief Returns whether the started command has @p argument.
        bool started_with(std::string_view argument) const
        {
            return has_argument(started(), argument);
        }

        /// @brief Ends every compiler with 3.
        ScriptedRunner runner_{[](const Command&)
                               {
                                   return ProcessOutcome{3, {}};
                               }};
        MemoryFiles files_;                               /**< Holds the response file. */
        NamedTarget one_{"one", "ONE_MACRO"};             /**< The first target of the table. */
        NamedTarget two_{"two", "TWO_MACRO"};             /**< The second target of the table. */
        ListedDevices devices_;                           /**< A machine without a GPU. */
        TargetTable targets_{{&one_, &two_}, devices_}; /**< The table. */
};

TEST_F(Small_CompileDriver, HandsALineWithoutSyclToItsOwnCompilerUnchanged)
{
    const Line arguments{"@missing.rsp", "-c", "a.cpp", "-fno-sycl"};

    const CompileOutcome outcome = compile({"--front-end", "sycl-clang++", "--launch", "c++",
                                            "@missing.rsp", "-c", "a.cpp", "-fno-sycl"});

    EXPECT_EQ(outcome.exit_code, 3);
    EXPECT_EQ(outcome.problem, "");
    EXPECT_EQ(started().program, "c++");
    EXPECT_EQ(started().arguments, arguments);
    EXPECT_TRUE(started().reads_response_files);
}

TEST_F(Small_CompileDriver, PutsThePassthroughLauncherBeforeTheCompiler)
{
    (void)compile({"--passthrough-launcher", "ccache", "--launch", "c++", "-c", "a.cpp"});

    EXPECT_EQ(started().program, "ccache");
    EXPECT_EQ(started().arguments, (Line{"c++", "-c", "a.cpp"}));
    EXPECT_FALSE(started().reads_response_files);
}

TEST_F(Small_CompileDriver, CompilesASyclLineWithTheFrontEndAndTheMacrosOfItsTargets)
{
    const CompileOutcome outcome =
        compile({"--front-end", "sycl-clang++", "--passthrough-launcher", "ccache", "--launch",
                 "c++", "-fsycl", "-fsycl-targets=two,one", "-c", "a.cpp"});

    EXPECT_EQ(outcome.exit_code, 3);
    EXPECT_EQ(started().program, "sycl-clang++");
    EXPECT_TRUE(started_with("-DONE_MACRO"));
    EXPECT_TRUE(started_with("-DTWO_MACRO"));
    EXPECT_TRUE(started_with("a.cpp"));
    EXPECT_FALSE(started_with("-fsycl"));
    EXPECT_FALSE(started_with("-fsycl-targets=two,one"));
}

TEST_F(Small_CompileDriver, FindsTheSyclOptionsInsideAResponseFile)
{
    (void)compile({"--launch", "c++", "@flags.rsp", "a.cpp"});

    EXPECT_EQ(started().program, "c++");
    EXPECT_TRUE(started_with("-DONE_MACRO"));
    EXPECT_FALSE(started_with("@flags.rsp"));
}

TEST_F(Small_CompileDriver, TakesTheDefaultFrontEndForALineTypedByHand)
{
    (void)compile({"-fsycl", "-fsycl-targets=one", "a.cpp"}, "default-clang++");

    EXPECT_EQ(started().program, "default-clang++");
}

TEST_F(Small_CompileDriver, PrintsTheNamesAListStandsForWithoutAFrontEnd)
{
    const CompileOutcome outcome = compile({"--expand-targets", "two,any-machine"});

    EXPECT_EQ(outcome.exit_code, 0);
    EXPECT_EQ(outcome.output, "two\none\n");
    EXPECT_TRUE(runner_.commands.empty());
}

TEST_F(Small_CompileDriver, HandsOnTheNoteAboutThisMachineWithACompile)
{
    const CompileOutcome outcome =
        compile({"--launch", "c++", "-fsycl", "-fsycl-targets=this-machine", "a.cpp"});

    EXPECT_TRUE(started_with("-DONE_MACRO"));
    EXPECT_TRUE(started_with("-DTWO_MACRO"));
    EXPECT_NE(outcome.note.find("no GPU"), std::string::npos) << outcome.note;
}

TEST(Small_CompileDriverFailure, NamesTheCompilerThatDoesNotStart)
{
    MemoryFiles files;
    ScriptedRunner runner(
        [](const Command&)
        {
            return ProcessOutcome{0, "no such file"};
        });
    ListedDevices devices;
    const TargetTable targets({}, devices);
    const CompileDriver driver(targets, runner, files);

    const CompileOutcome outcome = driver.run({"--launch", "c++", "a.cpp"}, "");

    EXPECT_EQ(outcome.exit_code, 1);
    EXPECT_EQ(outcome.problem, "cannot start 'c++': no such file");
}

/// @brief Holds a line the driver refuses and a word its message has to hold.
struct RefusedLine
{
        std::string_view label; /**< Names the row in the test's name. */
        Line line;              /**< The arguments of the driver. */
        std::string_view named; /**< What the message names. */
};

/// @brief Runs one refused line per row.
class Small_CompileDriverRefusal : public Small_CompileDriver,
                                   public testing::WithParamInterface<RefusedLine>
{
};

TEST_P(Small_CompileDriverRefusal, StartsNothingAndNamesTheCause)
{
    const CompileOutcome outcome = compile(GetParam().line);

    EXPECT_EQ(outcome.exit_code, 1);
    EXPECT_NE(outcome.problem.find(GetParam().named), std::string::npos) << outcome.problem;
    EXPECT_TRUE(runner_.commands.empty());
}

INSTANTIATE_TEST_SUITE_P(
    Small_Lines, Small_CompileDriverRefusal,
    testing::Values(
        RefusedLine{"UnknownTarget",
                    {"--launch", "c++", "-fsycl", "-fsycl-targets=one,three"},
                    "'three'; the targets are: one, two"},
        RefusedLine{"UnknownTargetToExpand", {"--expand-targets", "three"}, "'three'"},
        RefusedLine{"NoTarget", {"--launch", "c++", "-fsycl", "a.cpp"}, "one, two"},
        RefusedLine{"UnknownOption",
                    {"--launch", "c++", "-fsycl", "-fsycl-targets=one", "-fsycl-device-only"},
                    "'-fsycl-device-only'"},
        RefusedLine{"MsvcFrontEnd",
                    {"--launch", "clang-cl.exe", "-fsycl", "-fsycl-targets=one"},
                    "clang++"},
        RefusedLine{
            "MsvcCompilerBesideAFrontEnd",
            {"--front-end", "clang++", "--launch", "cl.exe", "-fsycl", "-fsycl-targets=one"},
            "clang++"},
        RefusedLine{"NoFrontEnd", {"-fsycl", "-fsycl-targets=one", "a.cpp"}, "SY_FRONT_END"},
        RefusedLine{"OptionWithoutValue", {"--front-end"}, "--front-end"},
        RefusedLine{"WindowsQuoting",
                    {"--launch", "c++", "--rsp-quoting=windows", "@flags.rsp"},
                    "--rsp-quoting=windows"}),
    [](const testing::TestParamInfo<RefusedLine>& row)
    {
        return std::string(row.param.label);
    });

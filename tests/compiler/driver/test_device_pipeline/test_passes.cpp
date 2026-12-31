/**************************************************************************/
/* test_passes.cpp                                                        */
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
 * @file test_passes.cpp
 * @brief Tests which passes a line with a GPU target runs and what each leaves for the next.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/device_pipeline.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/device_image/image_reader.hpp>
#include <SushiSYCL/driver/device_compiler.hpp>
#include <SushiSYCL/driver/device_target.hpp>
#include <SushiSYCL/driver/front_end.hpp>
#include <SushiSYCL/driver/machine_devices.hpp>

#include "../../memory_files.hpp"
#include "../../scripted_runner.hpp"
#include "../minimal_objects.hpp"

using namespace SushiSYCL::Compiler;

namespace
{
    /// @brief A target whose pass writes the names of its kernels, one per line.
    class ListedTarget final : public DeviceTarget, public DeviceCompiler
    {
        public:
            std::string_view spelling() const noexcept override
            {
                return "listed";
            }

            bool claims(std::string_view name) const noexcept override
            {
                return name == spelling();
            }

            std::vector<std::string> portable_names() const override
            {
                return {};
            }

            std::vector<std::string> names_on(const std::vector<MachineDevice>&) const override
            {
                return {};
            }

            std::vector<std::string> host_pass_macros() const override
            {
                return {};
            }

            const DeviceCompiler* device_compiler() const noexcept override
            {
                return this;
            }

            PassOptions pass_options(std::string_view, bool has_line_tables) const override
            {
                return {{has_line_tables ? "-lines" : "-no-lines"}, "-emit-list", ".list", problem};
            }

            DeviceCode finish(const DeviceBuild& build, ProcessRunner&,
                              FileStore& files) const override
            {
                const std::string name = files.read(build.code_path).value_or("");
                DeviceCode code;
                if (!name.empty())
                {
                    code.kernel_names = {name};
                    code.blocks = {{{'L', 'I', 'S', 'T'}, "code of " + name}};
                }
                return code;
            }

            std::string problem; /**< Why the target has no pass. */
    };

    /// @brief Returns whether @p command is a device pass.
    bool is_device_pass(const Command& command)
    {
        return has_argument(command, "-fsycl-is-device");
    }
} // namespace

/// @brief Runs lines whose front end prints one job for `a.cpp` and finds the kernel `fill`.
class Small_DevicePipeline : public testing::Test
{
    protected:
        /// @brief Prints a compile of `a.cpp` to `a.o` with the dependency file `a.d`.
        Small_DevicePipeline()
        {
            set_job(R"("-emit-obj" "-dependency-file" "a.d" "-o" "a.o")");
        }

        /// @brief Makes @p action the front end's answer to a query.
        void set_job(const std::string& action)
        {
            runner_.errors = " \"clang++\" \"-cc1\" \"-triple\" \"x86\" " + action +
                             " \"-x\" \"c++\" \"a.cpp\"\n";
        }

        /// @brief Compiles the line for the listed target.
        CompileOutcome compile(const std::vector<std::string>& arguments = {"-c", "a.cpp"},
                               bool has_line_tables = false)
        {
            return DevicePipeline(front_end_, runner_, files_)
                .compile(arguments, {{"listed", &target_}}, {"A_MACRO"}, has_line_tables);
        }

        /// @brief Returns the device passes that ran, in order.
        std::vector<Command> device_passes() const
        {
            std::vector<Command> passes;
            std::ranges::copy_if(runner_.commands, std::back_inserter(passes), is_device_pass);
            return passes;
        }

        /// @brief Returns the image the object at `a.o` holds behind the image's size.
        std::string image_of_object()
        {
            object_.bytes = files_.text("a.o");
            return object_.bytes.empty() ? "" : object_.contents().substr(16);
        }

        /// @brief Does what the front end does: the device pass lists the kernel, the host pass
        /// reads the integration header and writes its object and its dependencies.
        ProcessOutcome answer(const Command& command)
        {
            if (is_device_pass(command))
            {
                files_.files[value_after(command, "-o")] = kernel_;
                files_.files[value_after(command, "-dependency-file")] = "a.o: a.cpp gpu.hpp\n";
                return {device_exit_code_, {}};
            }
            if (has_argument(command, "-###"))
            {
                return {0, {}};
            }
            header_ = files_.text(value_after(command, "-include"));
            files_.files[value_after(command, "-o")] = minimal_elf().bytes;
            files_.files["a.o.sushisycl/host.txt"] = "a.cpp:1: warning\n";
            files_.files["a.d"] = "a.o: a.cpp a.o.sushisycl/integration.hpp\n";
            return {host_exit_code_, {}};
        }

        std::string kernel_ = "fill"; /**< The kernel of the source; empty for none. */
        int device_exit_code_ = 0;    /**< What the device pass ends with. */
        int host_exit_code_ = 0;      /**< What the host pass ends with. */
        std::string header_;          /**< The integration header the host pass read. */
        MinimalObject object_ = minimal_elf(); /**< The form of every object of the host pass. */
        MemoryFiles files_;           /**< The files of the compile. */
        ListedTarget target_;         /**< The one GPU target. */
        FrontEnd front_end_{"clang++"};
        ScriptedRunner runner_{[this](const Command& command)
                               {
                                   return answer(command);
                               }};
};

TEST_F(Small_DevicePipeline, PutsTheCodeOfTheDevicePassIntoTheObject)
{
    const CompileOutcome outcome = compile();

    EXPECT_EQ(outcome.exit_code, 0);
    EXPECT_EQ(outcome.problem, "");

    const std::string image = image_of_object();
    const auto read = SushiSYCL::DeviceImage::read_image(std::as_bytes(std::span(image)));
    ASSERT_EQ(read.status, SushiSYCL::DeviceImage::ImageReadStatus::Ok);
    ASSERT_EQ(read.image.targets.size(), 1U);
    EXPECT_EQ(read.image.targets[0].name, "listed");
    EXPECT_EQ(read.image.targets[0].kernel_names, std::vector<std::string_view>{"fill"});
}

TEST_F(Small_DevicePipeline, StartsTheHostPassBeforeTheDevicePass)
{
    (void)compile();

    ASSERT_EQ(runner_.commands.size(), 2U);
    EXPECT_TRUE(has_argument(runner_.commands[0], "-fsycl-is-host"));
    EXPECT_TRUE(is_device_pass(runner_.commands[1]));
}

TEST_F(Small_DevicePipeline, WritesTheObjectWhenBothPassesAreDone)
{
    (void)compile();

    EXPECT_EQ(value_after(runner_.commands[0], "-o"), "a.o.sushisycl/host.o");
    EXPECT_FALSE(files_.files.contains("a.o.sushisycl/host.o"));
}

TEST_F(Small_DevicePipeline, HandsOnWhatTheHostPassWrote)
{
    EXPECT_EQ(compile().messages, "a.cpp:1: warning\n");
    EXPECT_EQ(runner_.errors_paths, std::vector<std::string>{"a.o.sushisycl/host.txt"});
}

TEST_F(Small_DevicePipeline, WritesNoObjectAfterAFailedHostPass)
{
    host_exit_code_ = 3;
    const CompileOutcome outcome = compile();

    EXPECT_EQ(outcome.exit_code, 3);
    EXPECT_EQ(outcome.messages, "a.cpp:1: warning\n");
    EXPECT_FALSE(files_.files.contains("a.o"));
}

TEST_F(Small_DevicePipeline, RunsTheUsersLineAfterTheDevicePassWhenClangsDriverHasMoreToDo)
{
    const std::vector<std::vector<std::string>> lines{
        {"a.cpp"}, {"-c", "a.cpp", "-save-temps=obj"}, {"-c", "a.cpp", "-MJ", "a.json"}};
    for (const std::vector<std::string>& line : lines)
    {
        runner_.commands.clear();
        EXPECT_EQ(compile(line).exit_code, 0);
        ASSERT_EQ(runner_.commands.size(), 2U) << line.back();
        EXPECT_TRUE(is_device_pass(runner_.commands[0])) << line.back();
        EXPECT_FALSE(has_argument(runner_.commands[1], "-cc1")) << line.back();
        EXPECT_NE(header_.find(".incbin \"a.o.sushisycl/device.image\""), std::string::npos);
    }
}

TEST_F(Small_DevicePipeline, KeepsTheImageInCodeThatIsAssembledAfterTheFolderIsGone)
{
    for (const std::string action : {"-S", "-emit-llvm-bc"})
    {
        set_job("\"" + action + "\" \"-o\" \"a.o\"");
        EXPECT_EQ(compile().exit_code, 0);
        EXPECT_NE(header_.find("#embed \"device.image\""), std::string::npos) << action;
    }
}

TEST_F(Small_DevicePipeline, WritesLineTablesForADeviceOnlyWhenAsked)
{
    set_job(R"("-emit-obj" "-debug-info-kind=line-tables-only" "-o" "a.o")");
    (void)compile();
    (void)compile({"-c", "a.cpp"}, true);

    EXPECT_TRUE(has_argument(device_passes()[0], "-no-lines"));
    EXPECT_TRUE(has_argument(device_passes()[1], "-lines"));
}

TEST_F(Small_DevicePipeline, DeletesTheFolderOfTheCompile)
{
    (void)compile();
    EXPECT_TRUE(files_.folders.empty());
}

TEST_F(Small_DevicePipeline, ListsTheFilesOfBothPassesAsDependencies)
{
    (void)compile();
    EXPECT_EQ(files_.text("a.d"), "a.o: \\\n  a.cpp \\\n  gpu.hpp\n");
}

TEST_F(Small_DevicePipeline, EmbedsNothingForASourceWithoutAKernelAndSaysSo)
{
    kernel_ = "";
    const CompileOutcome outcome = compile();

    EXPECT_EQ(outcome.exit_code, 0);
    EXPECT_NE(outcome.note.find("'a.cpp' holds no kernel"), std::string::npos);
    EXPECT_EQ(files_.text("a.o"), minimal_elf().bytes);
}

TEST_F(Small_DevicePipeline, EndsWithTheExitCodeOfAFailedDevicePass)
{
    device_exit_code_ = 5;
    const CompileOutcome outcome = compile();

    EXPECT_EQ(outcome.exit_code, 5);
    EXPECT_EQ(outcome.messages, "");
    EXPECT_EQ(runner_.ended, 1);
    EXPECT_FALSE(files_.files.contains("a.o"));
}

TEST_F(Small_DevicePipeline, StartsNoPassForATargetWithoutItsTools)
{
    target_.problem = "the tools are missing";
    const CompileOutcome outcome = compile();

    EXPECT_EQ(outcome.exit_code, 1);
    EXPECT_EQ(outcome.problem, "the tools are missing");
    EXPECT_TRUE(runner_.commands.empty());
}

TEST_F(Small_DevicePipeline, FusesMultipliesAndAddsUnlessTheLineSaysHow)
{
    set_job(R"("-emit-obj" "-ffp-contract=on" "-o" "a.o")");
    (void)compile();
    (void)compile({"-c", "a.cpp", "-ffp-contract=on"});

    EXPECT_TRUE(has_argument(device_passes()[0], "-ffp-contract=fast"));
    EXPECT_TRUE(has_argument(device_passes()[1], "-ffp-contract=on"));
}

TEST_F(Small_DevicePipeline, WrapsSignedIntegersOnlyWhenTheLineAsksForIt)
{
    set_job(R"("-emit-obj" "-fwrapv" "-o" "a.o")");
    (void)compile();
    (void)compile({"-c", "a.cpp", "-fwrapv"});
    (void)compile({"-c", "a.cpp", "-fno-strict-overflow"});

    EXPECT_FALSE(has_argument(device_passes()[0], "-fwrapv"));
    EXPECT_TRUE(has_argument(device_passes()[0], "-fno-wrapv"));
    EXPECT_TRUE(has_argument(device_passes()[1], "-fwrapv"));
    EXPECT_TRUE(has_argument(device_passes()[2], "-fwrapv"));
}

TEST_F(Small_DevicePipeline, ReadsAPrecompiledHeaderOfItsOwn)
{
    set_job(R"("-emit-obj" "-include-pch" "all.pch" "-o" "a.o")");
    (void)compile();
    EXPECT_EQ(value_after(device_passes()[0], "-include-pch"), "all.pch.listed");
}

TEST_F(Small_DevicePipeline, WritesAPrecompiledHeaderPerPass)
{
    set_job(R"("-emit-pch" "-o" "all.pch")");
    (void)compile();

    ASSERT_EQ(runner_.commands.size(), 2U);
    EXPECT_TRUE(has_argument(runner_.commands[0], "-emit-pch"));
    EXPECT_EQ(value_after(runner_.commands[0], "-o"), "all.pch.listed");
}

TEST_F(Small_DevicePipeline, ListsWhatTheDeviceReadForAPrecompiledHeader)
{
    set_job(R"("-emit-pch" "-dependency-file" "a.d" "-o" "all.pch")");
    (void)compile();
    EXPECT_EQ(files_.text("a.d"), "a.o: \\\n  a.cpp \\\n  gpu.hpp\n");
    EXPECT_TRUE(files_.folders.empty());
}

TEST_F(Small_DevicePipeline, ChecksTheSyntaxOfBothPassesWithoutATool)
{
    target_.problem = "the tools are missing";
    set_job(R"("-fsyntax-only")");

    EXPECT_EQ(compile().problem, "");
    ASSERT_EQ(runner_.commands.size(), 2U);
    EXPECT_TRUE(has_argument(runner_.commands[0], "-fsyntax-only"));
}

TEST_F(Small_DevicePipeline, RunsNoDevicePassToPreprocess)
{
    set_job(R"("-E")");
    (void)compile();

    ASSERT_EQ(runner_.commands.size(), 1U);
    EXPECT_FALSE(is_device_pass(runner_.commands[0]));
}

TEST_F(Small_DevicePipeline, LetsTheHostPassReportALineClangRefuses)
{
    runner_.errors = "clang++: error: no such file or directory: 'a.cpp'\n";
    (void)compile();
    EXPECT_EQ(runner_.commands.size(), 1U);
}

TEST_F(Small_DevicePipeline, RefusesALineWithTwoSources)
{
    runner_.errors += runner_.errors;
    EXPECT_NE(compile().problem.find("several sources"), std::string::npos);
    EXPECT_TRUE(runner_.commands.empty());
}

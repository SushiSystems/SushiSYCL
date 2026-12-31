/**************************************************************************/
/* test_arithmetic.cpp                                                    */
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
 * @file test_arithmetic.cpp
 * @brief Tests the arithmetic of the code a real clang++ writes for a line's device pass.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/device_pipeline.hpp>

#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SushiSYCL/driver/device_compiler.hpp>
#include <SushiSYCL/driver/device_target.hpp>
#include <SushiSYCL/driver/front_end.hpp>
#include <SushiSYCL/driver/machine_devices.hpp>
#include <SushiSYCL/driver/system_file_store.hpp>
#include <SushiSYCL/driver/system_process_runner.hpp>

using namespace SushiSYCL::Compiler;

namespace
{
    /// @brief What a compile ends with once the device code is read.
    constexpr int K_CODE_IS_READ = 7;

    /// @brief A GPU whose pass writes LLVM code as text. The target hands it to its test and ends
    /// the compile, since the host pass has nothing to add.
    class ReadTarget final : public DeviceTarget, public DeviceCompiler
    {
        public:
            /// @brief Puts the code of each pass into @p code, which outlives the target.
            explicit ReadTarget(std::string& code) noexcept : code_(code)
            {
            }

            std::string_view spelling() const noexcept override
            {
                return "read";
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

            PassOptions pass_options(std::string_view, bool) const override
            {
                return {{"-triple", "nvptx64-nvidia-cuda"}, "-emit-llvm", ".ll", {}};
            }

            DeviceCode finish(const DeviceBuild& build, ProcessRunner&,
                              FileStore& files) const override
            {
                code_ = files.read(build.code_path).value_or("");
                DeviceCode code;
                code.exit_code = K_CODE_IS_READ;
                return code;
            }

        private:
            std::string& code_; /**< Receives the code. */
    };
} // namespace

/// @brief Compiles a source that adds two numbers, in a folder named after its test.
class Medium_DeviceArithmetic : public testing::Test
{
    protected:
        Medium_DeviceArithmetic()
            : folder_(testing::TempDir() + "sushisycl_arithmetic_" +
                      testing::UnitTest::GetInstance()->current_test_info()->name())
        {
        }

        ~Medium_DeviceArithmetic() override
        {
            files_.remove_folder(folder_);
        }

        void SetUp() override
        {
            if (std::string_view(SY_KERNEL_FRONT_END).empty())
            {
                GTEST_SKIP() << "no clang++ compiles the kernels of this tree";
            }
            ASSERT_TRUE(files_.create_folder(folder_));
            ASSERT_TRUE(files_.write(folder_ + "/sum.cpp",
                                     "[[clang::sycl_external]] int sum(int a, int b)\n"
                                     "{\n"
                                     "    return a + b;\n"
                                     "}\n"));
        }

        /// @brief Returns the device code of a line with @p options.
        std::string code_of(std::vector<std::string> options)
        {
            options.insert(options.end(),
                           {"-c", folder_ + "/sum.cpp", "-o", folder_ + "/sum.o"});
            std::string code;
            const ReadTarget target(code);
            const FrontEnd front_end(SY_KERNEL_FRONT_END);
            SystemProcessRunner runner;
            const CompileOutcome outcome = DevicePipeline(front_end, runner, files_)
                                               .compile(options, {{"read", &target}}, {}, false);
            EXPECT_EQ(outcome.exit_code, K_CODE_IS_READ);
            EXPECT_EQ(outcome.problem, "");
            return code;
        }

    private:
        std::string folder_;    /**< Holds the source and the object. */
        SystemFileStore files_; /**< Reaches the folder. */
};

TEST_F(Medium_DeviceArithmetic, PromisesThatASignedSumDoesNotOverflow)
{
    const std::string code = code_of({});

    EXPECT_NE(code.find("add nsw i32"), std::string::npos) << code;
}

TEST_F(Medium_DeviceArithmetic, KeepsThePromiseOfALineThatMakesIt)
{
    const std::string code = code_of({"-fno-wrapv"});

    EXPECT_NE(code.find("add nsw i32"), std::string::npos) << code;
}

TEST_F(Medium_DeviceArithmetic, LetsASignedSumWrapWhenTheLineAsksForIt)
{
    const std::string code = code_of({"-fwrapv"});

    EXPECT_NE(code.find("add i32"), std::string::npos) << code;
}

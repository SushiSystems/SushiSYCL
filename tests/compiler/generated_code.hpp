/**************************************************************************/
/* generated_code.hpp                                                     */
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
 * @file generated_code.hpp
 * @brief Runs a front end with a target's options and returns the code it writes.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiSYCL/driver/device_compiler.hpp>
#include <SushiSYCL/driver/process_runner.hpp>
#include <SushiSYCL/driver/system_file_store.hpp>
#include <SushiSYCL/driver/system_process_runner.hpp>

/// @brief Holds the code of one device pass, or why there is none.
struct GeneratedCode
{
        std::string text;    /**< What the pass wrote. */
        std::string problem; /**< What the front end said; empty when it wrote the code. */
};

/// @brief Says how a source without a header names an entry point and a work-item of a target.
struct EntrySpelling
{
        std::string attribute; /**< Makes a function an entry point. */
        std::string item;      /**< Reads the id of the work-item, or stands for one. */
};

/// @brief Compiles sources that include nothing, each in a folder named after its test.
class GeneratedCodeTest : public testing::Test
{
    protected:
        /// @brief Takes the clang++ that compiles the kernels of this tree, empty for none.
        explicit GeneratedCodeTest(std::string front_end)
            : front_end_(std::move(front_end)),
              folder_(testing::TempDir() + "sushisycl_code_" +
                      testing::UnitTest::GetInstance()->current_test_info()->name())
        {
        }

        ~GeneratedCodeTest() override
        {
            files_.remove_folder(folder_);
        }

        void SetUp() override
        {
            if (front_end_.empty())
            {
                GTEST_SKIP() << "no clang++ compiles the kernels of this tree";
            }
        }

        /**
         * @brief Returns the code of @p source for a target.
         * @param options What the target asks of the front end.
         * @param output The option that names the form of the code: `-S` or `-emit-llvm`.
         */
        GeneratedCode code_of(const std::string& source,
                              const SushiSYCL::Compiler::PassOptions& options,
                              const std::string& output, const EntrySpelling& spelling)
        {
            const std::string source_path = folder_ + "/kernel.cpp";
            const std::string code_path = folder_ + "/kernel.code";
            if (!files_.create_folder(folder_) || !files_.write(source_path, source))
            {
                return {{}, "the folder of the test cannot be written"};
            }
            SushiSYCL::Compiler::Command command{front_end_, {"-cc1"}, true};
            std::vector<std::string>& line = command.arguments;
            line.insert(line.end(), options.arguments.begin(), options.arguments.end());
            line.insert(line.end(),
                        {"-std=c++17", "-DENTRY=" + spelling.attribute, "-DITEM=" + spelling.item,
                         output, "-o", code_path, "-x", "c++", source_path});
            const SushiSYCL::Compiler::CapturedRun run =
                SushiSYCL::Compiler::SystemProcessRunner().capture(command);
            std::optional<std::string> code = files_.read(code_path);
            if (!run.outcome.problem.empty() || run.outcome.exit_code != 0 || !code)
            {
                return {{}, run.outcome.problem + run.errors + " (no code)"};
            }
            return {std::move(*code), {}};
        }

        /// @brief Returns the last form @p compiler makes of @p source for the target @p name.
        GeneratedCode finished_code_of(const std::string& source,
                                       const SushiSYCL::Compiler::DeviceCompiler& compiler,
                                       const std::string& name, const EntrySpelling& spelling)
        {
            const SushiSYCL::Compiler::PassOptions options = compiler.pass_options(name, false);
            GeneratedCode pass = code_of(source, options, options.output_action, spelling);
            if (!pass.problem.empty())
            {
                return pass;
            }
            SushiSYCL::Compiler::SystemProcessRunner runner;
            SushiSYCL::Compiler::DeviceCode code =
                compiler.finish({name, front_end_, folder_ + "/kernel.code", false}, runner, files_);
            if (code.blocks.empty())
            {
                return {{}, code.problem + " (no code)"};
            }
            return {std::move(code.blocks.back().bytes), {}};
        }

    private:
        std::string front_end_;                     /**< The clang++ under the options. */
        std::string folder_;                        /**< Holds the source and the code. */
        SushiSYCL::Compiler::SystemFileStore files_; /**< Reaches the folder. */
};

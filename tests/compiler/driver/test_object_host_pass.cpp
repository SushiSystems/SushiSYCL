/**************************************************************************/
/* test_object_host_pass.cpp                                              */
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
 * @file test_object_host_pass.cpp
 * @brief Tests what becomes of the object and the messages of a host pass that runs beside others.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/object_host_pass.hpp>

#include <gtest/gtest.h>

#include <string>

#include <SushiSYCL/driver/front_end.hpp>
#include <SushiSYCL/driver/temporary_files.hpp>

#include "../memory_files.hpp"
#include "../scripted_runner.hpp"
#include "minimal_objects.hpp"

using namespace SushiSYCL::Compiler;

/// @brief Runs the host pass of `a.cpp` in the folder of `a.o`.
class Small_ObjectHostPass : public testing::Test
{
    protected:
        /// @brief Starts the pass.
        CompileOutcome start()
        {
            return pass_.start({"-cc1", "-emit-obj", "-o", "a.o", "a.cpp"}, {});
        }

        /// @brief Starts the pass and finishes it with @p image.
        CompileOutcome compile(const std::string& image)
        {
            (void)start();
            return pass_.finish(image, "a.o");
        }

        std::string object_ = minimal_elf().bytes; /**< What the pass writes as its object. */
        std::string messages_;                     /**< What the pass writes as its errors. */
        MemoryFiles files_;                        /**< The files of the compile. */
        TemporaryFiles folder_{files_, "a.o", false};
        FrontEnd front_end_{"clang++"};
        ScriptedRunner runner_{[this](const Command& command) -> ProcessOutcome
                               {
                                   files_.files[value_after(command, "-o")] = object_;
                                   files_.files[runner_.errors_paths.back()] = messages_;
                                   return {0, {}};
                               }};
        ObjectHostPass pass_{front_end_, runner_, files_, folder_};
};

TEST_F(Small_ObjectHostPass, PutsTheObjectWithItsImageInPlace)
{
    const CompileOutcome outcome = compile("the image");

    EXPECT_EQ(outcome.exit_code, 0);
    EXPECT_EQ(outcome.problem, "");
    EXPECT_NE(files_.text("a.o").find("the image"), std::string::npos);
}

TEST_F(Small_ObjectHostPass, LeavesTheObjectAsItIsWithoutAnImage)
{
    EXPECT_EQ(compile("").exit_code, 0);
    EXPECT_EQ(files_.text("a.o"), object_);
}

TEST_F(Small_ObjectHostPass, WritesNoObjectWhenTheImageHasNoPlaceInIt)
{
    object_ = "no object file";
    const CompileOutcome outcome = compile("the image");

    EXPECT_EQ(outcome.exit_code, 1);
    EXPECT_EQ(outcome.problem, "the host pass wrote no ELF or COFF object of 64 bits");
    EXPECT_FALSE(files_.files.contains("a.o"));
}

TEST_F(Small_ObjectHostPass, GivesItsMessagesWithPlainLineEnds)
{
    messages_ = "a.cpp:1: warning\r\n1 warning generated.\r\n";
    EXPECT_EQ(compile("").messages, "a.cpp:1: warning\n1 warning generated.\n");
}

TEST_F(Small_ObjectHostPass, SaysWhyItDidNotStart)
{
    runner_.start_problem = "no such file";
    EXPECT_EQ(start().problem, "cannot start 'clang++': no such file");
}

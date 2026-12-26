/**************************************************************************/
/* test_compile_timing.cpp                                                */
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
 * @file test_compile_timing.cpp
 * @brief Tests the turns of the compiles and the lines that are printed.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/compile_time/README.md
 */

#include <chrono>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "compile_timing.hpp"

namespace CompileTimeBenchmark::Testing
{
    namespace
    {
        /// @brief Is a clock a test moves.
        class HandClock final : public ProcessorClock
        {
            public:
                std::chrono::duration<double> time() const override
                {
                    return now;
                }

                std::chrono::duration<double> now{0}; /**< Is what the clock shows. */
        };

        /// @brief Takes the next of the given times for each program and starts none.
        class ScriptedRunner final : public SushiSYCL::Compiler::ProcessRunner
        {
            public:
                /// @brief Moves @p clock by one of @p seconds for each program.
                ScriptedRunner(HandClock& clock, std::vector<double> seconds)
                    : clock_(clock), seconds_(std::move(seconds))
                {

                }

                SushiSYCL::Compiler::ProcessOutcome
                run(const SushiSYCL::Compiler::Command& command) override
                {
                    clock_.now += std::chrono::duration<double>(seconds_[programs.size()]);
                    programs.push_back(command.program);
                    return {command.program == "broken" ? 1 : 0, ""};
                }

                SushiSYCL::Compiler::CapturedRun
                capture(const SushiSYCL::Compiler::Command& command) override
                {
                    return {run(command), ""};
                }

                SushiSYCL::Compiler::StartedRun start(const SushiSYCL::Compiler::Command&,
                                                      const std::string&) override
                {
                    return {nullptr, "this runner starts nothing beside the test"};
                }

                std::vector<std::string> programs; /**< Are the started programs, in order. */

            private:
                HandClock& clock_;            /**< Is moved by every program. */
                std::vector<double> seconds_; /**< Are the times, one per program. */
        };

        /// @brief Returns the compile of `a.cpp` in @p tree by the program of that name.
        CompileCase case_of(const std::string& tree)
        {
            return {"a.cpp", tree, ".", {tree, {}}};
        }
    } // namespace

    /// @brief Tests that the compiles take turns, each with the median and range of its own times.
    TEST(Small_CompileTiming, TheCompilesTakeTurns)
    {
        HandClock clock;
        ScriptedRunner runner(clock, {5.0, 1.0, 4.0, 3.0, 6.0, 2.0});
        std::ostringstream out;

        EXPECT_TRUE(time_compiles({case_of("dpcpp"), case_of("sushisycl")}, 3, runner, clock, out));

        EXPECT_EQ(runner.programs, (std::vector<std::string>{"dpcpp", "sushisycl", "dpcpp",
                                                             "sushisycl", "dpcpp", "sushisycl"}));
        EXPECT_EQ(out.str(),
                  "processor time, 3 samples, the compiles in turn: median (least-most)\n"
                  "a.cpp dpcpp 5.00 s (4.00-6.00)\n"
                  "a.cpp sushisycl 2.00 s (1.00-3.00)\n");
    }

    /// @brief Tests that a compile that fails ends the run, since its time would mean nothing.
    TEST(Small_CompileTiming, AFailedCompileEndsTheRun)
    {
        HandClock clock;
        ScriptedRunner runner(clock, {1.0, 1.0});
        std::ostringstream out;

        EXPECT_FALSE(
            time_compiles({case_of("broken"), case_of("sushisycl")}, 3, runner, clock, out));

        EXPECT_EQ(out.str(), "a.cpp broken wrong\n");
        EXPECT_EQ(runner.programs.size(), 1u);
    }
} // namespace CompileTimeBenchmark::Testing

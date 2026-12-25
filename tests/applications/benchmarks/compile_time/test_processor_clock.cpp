/**************************************************************************/
/* test_processor_clock.cpp                                               */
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
 * @file test_processor_clock.cpp
 * @brief Tests that the clock counts a started program and not this one.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/compile_time/README.md
 */

#include <chrono>
#include <string>

#include <gtest/gtest.h>

#include <SushiSYCL/driver/system_process_runner.hpp>

#include "processor_clock.hpp"

namespace CompileTimeBenchmark::Testing
{
    namespace
    {
        /// @brief Returns a program of the system that computes for many ticks of the clock.
        SushiSYCL::Compiler::Command busy_program()
        {
#if defined(_WIN32)
            return {"cmd.exe", {"/d", "/c", "for /L %i in (1,1,500000) do @rem"}};
#else
            return {"/bin/sh", {"-c", "i=0; while [ $i -lt 500000 ]; do i=$((i+1)); done"}};
#endif
        }

        /// @brief Computes in this process for many ticks of the clock.
        void compute_here()
        {
            volatile unsigned counter = 0;
            while (counter < 50'000'000)
            {
                counter = counter + 1;
            }
        }
    } // namespace

    /// @brief Tests that the clock moves by the time of an ended program and by that alone.
    TEST(Medium_ProcessorClock, AnEndedProgramMovesTheClock)
    {
        const OpenedClock opened = open_processor_clock();
        ASSERT_NE(opened.clock, nullptr) << opened.problem;
        const std::chrono::duration<double> start = opened.clock->time();

        SushiSYCL::Compiler::SystemProcessRunner runner;
        ASSERT_EQ(runner.run(busy_program()).exit_code, 0);
        const std::chrono::duration<double> ended = opened.clock->time();

        EXPECT_GT(ended, start);
        compute_here();
        EXPECT_NEAR(opened.clock->time().count(), ended.count(), 0.02);
    }
} // namespace CompileTimeBenchmark::Testing

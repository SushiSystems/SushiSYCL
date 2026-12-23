/**************************************************************************/
/* test_signals_linux.cpp                                                 */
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
 * @file test_signals_linux.cpp
 * @brief Tests the exit code of a program a signal ends.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/system_process_runner.hpp>

#if defined(__linux__)

#include <gtest/gtest.h>

using SushiSYCL::Compiler::SystemProcessRunner;

TEST(Medium_SystemProcessRunnerSignal, ReportsASignalAsAShellDoes)
{
    SystemProcessRunner runner;

    EXPECT_EQ(runner.run({"sh", {"-c", "kill -TERM $$"}, false}).exit_code, 128 + 15);
}

#endif

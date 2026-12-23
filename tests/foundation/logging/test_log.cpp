/**************************************************************************/
/* test_log.cpp                                                           */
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
 * @file test_log.cpp
 * @brief Tests that the SY_LOG macros hand their records to SushiLog.
 * @author Mustafa Garip
 * @see tests/foundation/logging/README.md
 */

#include <SushiSYCL/logging/log.hpp>

#include <gtest/gtest.h>

#include <SushiLog/log/log_calls.hpp>
#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/logging/sushisycl_log_project.hpp>

namespace
{
    /// @brief Is the category these tests log under.
    constexpr SushiLog::LogCategory K_CATEGORY =
        SushiLog::make_log_category(SushiSYCL::K_SUSHISYCL_LOG_PROJECT, "logging_tests");
} // namespace

TEST(Small_Log, SendsAWarningWithItsProjectModuleAndText)
{
    const SushiLog::LogCapture capture;
    SY_LOG_WARN(K_CATEGORY, "{} of {} plugins loaded", 1, 2);
    const auto records = capture.records();
    ASSERT_EQ(records.size(), 1U);
    EXPECT_EQ(records[0].level, SushiLog::LogLevel::Warn);
    EXPECT_EQ(records[0].project, "sushisycl");
    EXPECT_EQ(records[0].module, "logging_tests");
    EXPECT_EQ(records[0].message, "1 of 2 plugins loaded");
}

TEST(Small_Log, LeavesTheArgumentsOfASilentCallAlone)
{
    const SushiLog::LogCapture capture;
    SushiLog::set_log_level(K_CATEGORY, SushiLog::LogLevel::Error);
    int calls = 0;
    SY_LOG_WARN(K_CATEGORY, "{}", ++calls);
    SushiLog::set_log_level(K_CATEGORY, SushiLog::LogLevel::Warn);
    EXPECT_EQ(calls, 0);
    EXPECT_TRUE(capture.records().empty());
}

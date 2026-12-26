/**************************************************************************/
/* test_logged_plugin_report.cpp                                          */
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
 * @file test_logged_plugin_report.cpp
 * @brief Tests the level and the text of the lines about plugins.
 * @author Mustafa Garip
 * @see tests/runtime/runtime_root/README.md
 */

#include <SushiSYCL/runtime_root/logged_plugin_report.hpp>

#include <gtest/gtest.h>

#include <SushiLog/log/log_capture.hpp>

using SushiSYCL::Runtime::LoggedPluginReport;

TEST(Small_LoggedPluginReport, WarnsAboutAPluginThatIsLeftOut)
{
    const SushiLog::LogCapture capture;
    LoggedPluginReport().left_out("the plugin {x} gave no backend; left out");

    const auto records = capture.records();
    ASSERT_EQ(records.size(), 1U);
    EXPECT_EQ(records[0].level, SushiLog::LogLevel::Warn);
    EXPECT_EQ(records[0].message, "the plugin {x} gave no backend; left out");
}

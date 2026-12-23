/**************************************************************************/
/* test_process_runtime.cpp                                               */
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
 * @file test_process_runtime.cpp
 * @brief Tests the one runtime of the process in a program without plugins beside it.
 * @author Mustafa Garip
 * @see tests/runtime/runtime_root/README.md
 */

#include <SushiSYCL/runtime_root/process_runtime.hpp>

#include <gtest/gtest.h>

#include <thread>

#include <SushiLog/log/log_capture.hpp>

TEST(Medium_ProcessRuntime, IsOneObjectForEveryThread)
{
    const SushiSYCL::Runtime::Runtime* elsewhere = nullptr;
    std::jthread(
        [&elsewhere]
        {
            elsewhere = &SushiSYCL::Runtime::process_runtime();
        })
        .join();
    EXPECT_EQ(&SushiSYCL::Runtime::process_runtime(), elsewhere);
}

TEST(Medium_ProcessRuntime, RunsHostTasksWithoutADevice)
{
    bool has_run = false;
    const auto end = SushiSYCL::Runtime::process_runtime().host_tasks().run(
        [&has_run]
        {
            has_run = true;
            return SushiSYCL::Status::Ok;
        },
        {});
    ASSERT_TRUE(end);
    EXPECT_EQ(end.value().wait(), SushiSYCL::Status::Ok);
    EXPECT_TRUE(has_run);
}

TEST(Medium_ProcessRuntime, FindsNoDeviceWithoutAPluginBesideIt)
{
    const SushiLog::LogCapture capture;
    EXPECT_EQ(SushiSYCL::Runtime::process_runtime().default_device().status(),
              SushiSYCL::Status::NoDevice);
}

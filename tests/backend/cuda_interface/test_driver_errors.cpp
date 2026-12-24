/**************************************************************************/
/* test_driver_errors.cpp                                                 */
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
 * @file test_driver_errors.cpp
 * @brief Tests what is logged about a failed call.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_errors.hpp>

#include <string>

#include <gtest/gtest.h>

#include <SushiLog/log/log_capture.hpp>

#include "fake_vendor.hpp"

using SushiSYCL::Status;
using SushiSYCL::CudaInterface::checked;

TEST_F(Small_CudaInterface, FailedCallIsLoggedInTheWordsOfTheDriver)
{
    const SushiLog::LogCapture capture;

    EXPECT_EQ(checked<FakeVendor>(*api_, "fakeCall", 2), Status::OutOfDeviceMemory);
    ASSERT_EQ(capture.records().size(), 1U);
    const std::string message = capture.records()[0].message;
    EXPECT_NE(message.find("fakeCall"), std::string::npos);
    EXPECT_NE(message.find("ERROR_OF_THE_TEST"), std::string::npos);
    EXPECT_NE(message.find("words of the test"), std::string::npos);
}

TEST_F(Small_CudaInterface, KernelStoppedByTheSystemNamesTheSettingThatStoppedIt)
{
    const SushiLog::LogCapture capture;

    EXPECT_EQ(checked<FakeVendor>(*api_, "fakeCall", SushiSYCL::CudaInterface::K_LAUNCH_TIMEOUT),
              Status::DeviceLost);
    ASSERT_EQ(capture.records().size(), 1U);
    EXPECT_NE(capture.records()[0].message.find("TdrDelay"), std::string::npos);
}

TEST_F(Small_CudaInterface, SucceededCallLogsNothing)
{
    const SushiLog::LogCapture capture;

    EXPECT_EQ(checked<FakeVendor>(*api_, "fakeCall", 0), Status::Ok);
    EXPECT_TRUE(capture.records().empty());
}

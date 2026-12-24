/**************************************************************************/
/* test_open_device.cpp                                                   */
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
 * @file test_open_device.cpp
 * @brief Tests that a call is made in the context of its device.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/open_device.hpp>

#include <gtest/gtest.h>

#include <SushiLog/log/log_capture.hpp>

#include "fake_vendor.hpp"

using SushiSYCL::Status;

TEST_F(Small_CudaInterface, CallIsMadeInTheContextOfItsDevice)
{
    fake_record().current = 7;

    EXPECT_EQ(device_->call(api_->event_query, nullptr), Status::Ok);
    EXPECT_EQ(fake_record().current, 0);
}

TEST_F(Small_CudaInterface, CallIsNotMadeInAnotherContext)
{
    fake_record().failures["enter"] = 1;

    EXPECT_EQ(device_->call(api_->event_query, nullptr), Status::DeviceLost);
    EXPECT_EQ(fake_record().calls_of("event_query"), 0U);
}

TEST_F(Small_CudaInterface, CallThatFailsReturnsWhatTheErrorMeans)
{
    fake_record().failures["mem_free_host"] = 2;
    const SushiLog::LogCapture capture;

    EXPECT_EQ(device_->call(api_->mem_free_host, nullptr), Status::OutOfDeviceMemory);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST_F(Small_CudaInterface, DeviceWhoseContextFailsDoesNotOpen)
{
    fake_record().failures["enter"] = 1;

    EXPECT_EQ(FakeDevice::open(api_, 1).status(), Status::DeviceLost);
}

/**************************************************************************/
/* test_device_listing.cpp                                                */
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
 * @file test_device_listing.cpp
 * @brief Tests how many devices a driver lists, and why none.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/device_listing.hpp>

#include <gtest/gtest.h>

#include <string>

#include <SushiLog/log/log_capture.hpp>

#include "fake_vendor.hpp"

using SushiSYCL::CudaInterface::count_devices;

TEST_F(Small_CudaInterface, ListingCountsTheDevicesOfTheDriver)
{
    fake_record().device_count = 3;

    EXPECT_EQ(count_devices<FakeVendor>({api_, {}}), 3);
}

TEST_F(Small_CudaInterface, ListingWithoutADriverIsEmptyAndSaysWhy)
{
    const SushiLog::LogCapture capture;

    EXPECT_EQ(count_devices<FakeVendor>({nullptr, "the library is missing"}), 0);
    ASSERT_EQ(capture.records().size(), 1U);
    const std::string message = capture.records()[0].message;
    EXPECT_NE(message.find("the library is missing"), std::string::npos);
}

TEST_F(Small_CudaInterface, ListingOfADriverThatDoesNotStartIsEmpty)
{
    fake_record().failures["init"] = 100;
    const SushiLog::LogCapture capture;

    EXPECT_EQ(count_devices<FakeVendor>({api_, {}}), 0);
    ASSERT_EQ(capture.records().size(), 1U);
    const std::string message = capture.records()[0].message;
    EXPECT_NE(message.find("ERROR_OF_THE_TEST"), std::string::npos);
}

/**************************************************************************/
/* test_shared_parts.cpp                                                  */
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
 * @file test_shared_parts.cpp
 * @brief Tests which parts of a driver a device gets.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/shared_parts.hpp>

#include <gtest/gtest.h>

#include "fake_vendor.hpp"

using SushiSYCL::CudaInterface::shared_parts;

TEST_F(Small_CudaInterface, SharedPartsLeaveOutWhatTheDeviceLacks)
{
    EXPECT_NE(driver_.events, nullptr);
    EXPECT_NE(driver_.memory, nullptr);
    EXPECT_NE(driver_.peers, nullptr);
    EXPECT_EQ(driver_.cooperation, nullptr);
    EXPECT_EQ(driver_.ordered_memory, nullptr);
}

TEST_F(Small_CudaInterface, SharedPartsHaveWhatTheDeviceTells)
{
    fake_record().attributes = {{static_cast<int>(FakeAttribute::LaunchesTogether), 1},
                                {static_cast<int>(FakeAttribute::HasMemoryPools), 1}};
    const auto driver = shared_parts<FakeVendor>(device_);

    EXPECT_NE(driver.cooperation, nullptr);
    EXPECT_NE(driver.ordered_memory, nullptr);
}

TEST_F(Small_CudaInterface, SharedPartsLeaveTheVendorItsOwn)
{
    EXPECT_EQ(driver_.streams, nullptr);
    EXPECT_EQ(driver_.modules, nullptr);
    EXPECT_EQ(driver_.graphs, nullptr);
}

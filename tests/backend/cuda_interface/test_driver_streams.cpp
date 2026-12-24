/**************************************************************************/
/* test_driver_streams.cpp                                                */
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
 * @file test_driver_streams.cpp
 * @brief Tests what a launch, a set and a stream tell the driver.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_streams.hpp>

#include <array>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "fake_vendor.hpp"

using SushiSYCL::Status;

TEST_F(Small_CudaInterface, LaunchNamesTheDimensionThatVariesFastestFirst)
{
    const std::array<std::byte, 3> argument{std::byte{1}, std::byte{2}, std::byte{3}};
    FakeStreams streams(device_);

    ASSERT_EQ(streams.launch(stream_, launch_over(argument.data(), argument.size())), Status::Ok);
    EXPECT_EQ(fake_record().launch, K_FASTEST_FIRST);
}

TEST_F(Small_CudaInterface, LaunchHandsTheBytesOfTheKernelObjectOver)
{
    const std::array<std::byte, 3> argument{std::byte{1}, std::byte{2}, std::byte{3}};
    FakeStreams streams(device_);

    ASSERT_EQ(streams.launch(stream_, launch_over(argument.data(), argument.size())), Status::Ok);
    EXPECT_EQ(fake_record().argument, std::vector<std::byte>(argument.begin(), argument.end()));
    EXPECT_EQ(fake_record().launch_end, FakeVendor::K_LAUNCH_END);
}

TEST_F(Small_CudaInterface, SetCountsInUnitsOfThePattern)
{
    std::array<std::byte, 8> memory{};
    FakeStreams streams(device_);

    EXPECT_EQ(streams.set(stream_, memory.data(), {1, 1}, 8), Status::Ok);
    EXPECT_EQ(streams.set(stream_, memory.data(), {1, 2}, 4), Status::Ok);
    EXPECT_EQ(streams.set(stream_, memory.data(), {1, 4}, 2), Status::Ok);
    EXPECT_EQ(fake_record().calls_of("memset_d8_async"), 1U);
    EXPECT_EQ(fake_record().calls_of("memset_d16_async"), 1U);
    EXPECT_EQ(fake_record().calls_of("memset_d32_async"), 1U);
}

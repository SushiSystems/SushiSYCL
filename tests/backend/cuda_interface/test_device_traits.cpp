/**************************************************************************/
/* test_device_traits.cpp                                                 */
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
 * @file test_device_traits.cpp
 * @brief Tests what is read about a device.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/device_traits.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include <SushiLog/log/log_capture.hpp>

#include "fake_vendor.hpp"

using namespace SushiSYCL::CudaInterface;

TEST_F(Small_CudaInterface, TraitsNameTheSlowestDimensionFirst)
{
    fake_record().attributes = {{static_cast<int>(FakeAttribute::GroupSizeX), 30},
                                {static_cast<int>(FakeAttribute::GroupSizeY), 20},
                                {static_cast<int>(FakeAttribute::GroupSizeZ), 10}};
    const auto traits = read_traits<FakeVendor>(*api_, 0, "12.6");

    EXPECT_EQ(traits.group_sizes, (std::array<std::uint64_t, 3>{10, 20, 30}));
    EXPECT_EQ(traits.name, "Test GPU");
    EXPECT_EQ(traits.driver_version, "12.6");
}

TEST_F(Small_CudaInterface, TraitsCountTheClocksInMegahertz)
{
    fake_record().attributes = {{static_cast<int>(FakeAttribute::ClockRate), 1665000},
                                {static_cast<int>(FakeAttribute::MemoryClockRate), 9501000},
                                {static_cast<int>(FakeAttribute::MemoryBusWidth), 384}};
    const auto traits = read_traits<FakeVendor>(*api_, 0, "12.6");

    EXPECT_EQ(traits.clock_mhz, 1665U);
    EXPECT_EQ(traits.memory_clock_mhz, 9501U);
    EXPECT_EQ(traits.memory_bus_bits, 384U);
}

TEST_F(Small_CudaInterface, TraitsSayWhetherTheMemoryCorrectsErrors)
{
    fake_record().attributes = {{static_cast<int>(FakeAttribute::CorrectsErrors), 0}};
    EXPECT_FALSE(read_traits<FakeVendor>(*api_, 0, "12.6").corrects_errors);
    fake_record().attributes = {{static_cast<int>(FakeAttribute::CorrectsErrors), 1}};
    EXPECT_TRUE(read_traits<FakeVendor>(*api_, 0, "12.6").corrects_errors);
}

TEST_F(Small_CudaInterface, TraitsAreEmptyWhereTheDriverRefusesTheQuestion)
{
    fake_record().failures = {{"device_get_uuid", 1}, {"device_get_pci_bus_id", 1}};
    const auto traits = read_traits<FakeVendor>(*api_, 0, "12.6");

    EXPECT_FALSE(traits.uuid);
    EXPECT_TRUE(traits.pci_address.empty());
}

TEST_F(Small_CudaInterface, FreeMemoryIsReadWithoutTouchingTheContextOfTheThread)
{
    fake_record().free_bytes = 4096;
    fake_record().current = 7;

    EXPECT_EQ(read_free_memory<FakeVendor>(*api_, 0), 4096U);
    EXPECT_EQ(fake_record().current, 7);
}

TEST_F(Small_CudaInterface, FreeMemoryIsUnknownWhenTheDriverRefuses)
{
    fake_record().failures["mem_get_info"] = 1;
    const SushiLog::LogCapture capture;

    EXPECT_FALSE(read_free_memory<FakeVendor>(*api_, 0));
}

/**************************************************************************/
/* test_driver_cooperation.cpp                                            */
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
 * @file test_driver_cooperation.cpp
 * @brief Tests launches whose groups wait for each other.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_cooperation.hpp>

#include <array>
#include <cstddef>

#include <gtest/gtest.h>

#include "fake_vendor.hpp"

using SushiSYCL::Status;
using SushiSYCL::CudaInterface::shared_parts;

namespace
{
    /// @brief Opens a device with 10 processors whose groups may wait for each other.
    class Small_CudaCooperation : public Small_CudaInterface
    {
        protected:
            void SetUp() override
            {
                fake_record().attributes = {
                    {static_cast<int>(FakeAttribute::LaunchesTogether), 1},
                    {static_cast<int>(FakeAttribute::ComputeUnits), 10}};
                driver_ = shared_parts<FakeVendor>(device_);
            }
    };
} // namespace

TEST_F(Small_CudaCooperation, CountsTheGroupsOfAllProcessors)
{
    SushiSYCL::GpuBackend::GridLaunch launch;
    launch.sizes = {1, 2, 64};

    // A processor of the fake driver holds 256 work-items, so 2 of these groups.
    EXPECT_EQ(driver_.cooperation->resident_groups(launch).value(), 20U);
}

TEST_F(Small_CudaCooperation, LaunchesWithTheAddressOfTheKernelObject)
{
    const std::array<std::byte, 2> argument{};
    const auto launch = launch_over(argument.data(), argument.size());

    ASSERT_EQ(driver_.cooperation->launch_together(stream_, launch), Status::Ok);
    EXPECT_EQ(fake_record().launch, K_FASTEST_FIRST);
    EXPECT_EQ(fake_record().parameter, argument.data());
}

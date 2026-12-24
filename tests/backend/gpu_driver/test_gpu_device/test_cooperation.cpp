/**************************************************************************/
/* test_cooperation.cpp                                                   */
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
 * @file test_cooperation.cpp
 * @brief Checks the launches of a GPU whose work-groups wait for each other.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_device.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

#include <SushiLog/log/log_capture.hpp>
#include <SushiSYCL/group_progress/cooperative_launch.hpp>

#include "recorded_image.hpp"
#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Opens a context with one stream and one kernel for each test.
    class Small_GpuCooperation : public testing::Test
    {
        protected:
            void SetUp() override
            {
                const std::vector<const SushiSYCL::DeviceImage::Image*> images{&image_};
                launch_.kernel = context_->kernels().load({"kernel", nullptr, images}).value();
                launch_.argument = &K_ARGUMENT;
                launch_.argument_size = sizeof K_ARGUMENT;
                launch_.argument_alignment = alignof(int);
                launch_.global_range = {1, 4, 64};
                launch_.local_range = {1, 2, 32};
                launch_.dynamic_local_size = 128;
            }

            static constexpr int K_ARGUMENT = 5;
            DriverRecord record_;
            std::vector<std::string_view> codes_{"code"};
            SushiSYCL::DeviceImage::Image image_ = image_of(codes_);
            std::unique_ptr<Context> context_ = open_recorded(record_);
            std::unique_ptr<Stream> stream_ = context_->create_stream().value();
            KernelLaunch launch_;
    };
} // namespace

TEST_F(Small_GpuCooperation, IsThereWhenTheDriverHasIt)
{
    EXPECT_NE(context_->capability<CooperativeLaunchCapability>(), nullptr);
    DriverRecord record;
    record.launches_together = false;
    EXPECT_EQ(open_recorded(record)->capability<CooperativeLaunchCapability>(), nullptr);
}

TEST_F(Small_GpuCooperation, AsksForTheMostGroupsOfTheSizeAndNotOfTheNumber)
{
    auto* const cooperation = context_->capability<CooperativeLaunchCapability>();
    record_.resident_groups = 12;
    launch_.global_range = {1, 4000, 64};
    EXPECT_EQ(cooperation->most_groups(launch_).value(), 12U);
    EXPECT_EQ(record_.launch.sizes, (std::array<std::uint32_t, 3>{1, 2, 32}));
    EXPECT_EQ(record_.launch.dynamic_local_size, 128U);
}

TEST_F(Small_GpuCooperation, LaunchesTheGroupsOnTheStreamInOneCall)
{
    auto* const cooperation = context_->capability<CooperativeLaunchCapability>();
    record_.calls.clear();
    ASSERT_EQ(cooperation->launch(*stream_, launch_), Status::Ok);
    EXPECT_EQ(record_.calls, std::vector<std::string>{"launch_together"});
    EXPECT_EQ(record_.launch.counts, (std::array<std::uint32_t, 3>{1, 2, 2}));
    EXPECT_EQ(record_.launch.argument, launch_.argument);
}

TEST_F(Small_GpuCooperation, RefusesAKernelObjectOfAnotherSizeAsAPlainLaunchDoes)
{
    record_.argument_size = 24;
    context_->kernels().release(image_);
    SetUp();
    auto* const cooperation = context_->capability<CooperativeLaunchCapability>();
    const SushiLog::LogCapture capture;
    EXPECT_EQ(cooperation->launch(*stream_, launch_), Status::BackendFailure);
    EXPECT_EQ(capture.records().size(), 1U);
}

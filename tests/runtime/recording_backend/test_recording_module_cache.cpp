/**************************************************************************/
/* test_recording_module_cache.cpp                                        */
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
 * @file test_recording_module_cache.cpp
 * @brief Tests which kernels a recording module cache finds.
 * @author Mustafa Garip
 * @see tests/runtime/recording_backend/README.md
 */

#include <SushiSYCL/recording_backend/recording_module_cache.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::Recording;
using SushiSYCL::RecordingBackend::RecordingModuleCache;

TEST(Small_RecordingModuleCache, FindsEveryKernelUntilItIsToldNotTo)
{
    Recording recording;
    RecordingModuleCache modules(recording);
    const SushiSYCL::DeviceImage::Image image;
    recording.kernels = {Status::Ok, Status::Unsupported};
    EXPECT_EQ(modules.find_kernel(image, "fill").value(), &image);
    EXPECT_EQ(modules.find_kernel(image, "fill").status(), Status::Unsupported);
    EXPECT_TRUE(modules.find_kernel(image, "fill"));
}

TEST(Small_RecordingModuleCache, DescribesAKernelAsTheRecordingSays)
{
    Recording recording;
    RecordingModuleCache modules(recording);
    recording.kernel_facts.largest_group = 96;
    EXPECT_EQ(modules.describe(nullptr).value().largest_group, 96U);
}

TEST(Small_RecordingModuleCache, WritesDownWhatItIsAsked)
{
    Recording recording;
    RecordingModuleCache modules(recording);
    const SushiSYCL::DeviceImage::Image image;
    static_cast<void>(modules.find_kernel(image, "fill"));
    modules.release(image);
    EXPECT_EQ(recording.calls, (std::vector<std::string>{"find fill", "release image"}));
}

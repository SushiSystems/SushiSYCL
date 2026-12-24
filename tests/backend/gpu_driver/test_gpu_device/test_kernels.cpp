/**************************************************************************/
/* test_kernels.cpp                                                       */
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
 * @file test_kernels.cpp
 * @brief Tests how a GPU loads the code of images over a driver that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_device.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "recorded_image.hpp"
#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Result;
using SushiSYCL::Status;
using SushiSYCL::DeviceImage::Image;

namespace
{
    using Calls = std::vector<std::string>;

    /// @brief Loads the kernel @p name of @p image.
    Result<KernelHandle> load(Context& context, const Image& image, std::string_view name)
    {
        const std::vector<const Image*> images{&image};
        return context.kernels().load({name, nullptr, images});
    }
} // namespace

TEST(Small_GpuKernels, LoadsAnImageOnceForAllItsKernels)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::vector<std::string_view> codes{"code"};
    const Image image = image_of(codes);
    const KernelHandle first = load(*context, image, "a").value();
    const KernelHandle second = load(*context, image, "b").value();
    EXPECT_NE(first, second);
    EXPECT_EQ(load(*context, image, "a").value(), first);
    EXPECT_EQ(record.calls, (Calls{"load_module code", "find_function a", "find_function b"}));
}

TEST(Small_GpuKernels, TakesTheNextCodeWhenTheDeviceRefusesOne)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::vector<std::string_view> codes{"refused", "code"};
    const Image image = image_of(codes);
    EXPECT_TRUE(load(*context, image, "a"));
    EXPECT_EQ(record.calls, (Calls{"load_module refused", "load_module code", "find_function a"}));
}

TEST(Small_GpuKernels, RunsNoKernelOfAnImageWithoutCodeForTheDevice)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::vector<std::string_view> codes{"refused"};
    const Image image = image_of(codes);
    EXPECT_EQ(load(*context, image, "a").status(), Status::Unsupported);
}

TEST(Small_GpuKernels, TriesNoOtherCodeAfterTheDeviceBroke)
{
    DriverRecord record;
    record.failures["load_module"] = Status::DeviceLost;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::vector<std::string_view> codes{"code", "other"};
    const Image image = image_of(codes);
    EXPECT_EQ(load(*context, image, "a").status(), Status::DeviceLost);
    EXPECT_EQ(record.calls, (Calls{"load_module code"}));
}

TEST(Small_GpuKernels, UnloadsAReleasedImageAndLoadsItAnew)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::vector<std::string_view> codes{"code"};
    const Image image = image_of(codes);
    ASSERT_TRUE(load(*context, image, "a"));
    record.calls.clear();
    context->kernels().release(image);
    context->kernels().release(image);
    ASSERT_TRUE(load(*context, image, "a"));
    EXPECT_EQ(record.calls, (Calls{"unload_module", "load_module code", "find_function a"}));
}

TEST(Small_GpuKernels, DescribeTheFunctionBehindTheHandle)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    const std::vector<std::string_view> codes{"code"};
    const Image image = image_of(codes);
    const KernelHandle kernel = load(*context, image, "a").value();
    EXPECT_EQ(context->kernels().describe(kernel).value().largest_group, 128U);
    record.failures["describe"] = Status::BackendFailure;
    EXPECT_EQ(context->kernels().describe(kernel).status(), Status::BackendFailure);
}

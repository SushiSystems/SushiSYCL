/**************************************************************************/
/* test_device_flag.cpp                                                   */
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
 * @file test_device_flag.cpp
 * @brief Tests who answers a yes-or-no question about a device.
 * @author Mustafa Garip
 * @see tests/runtime/backend_interface/README.md
 */

#include <SushiSYCL/backend_interface/device_flag.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <string_view>

using namespace SushiSYCL;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Is a graphics processor that has 64-bit floating point and answers nothing else.
    class SmallGpu final : public Device
    {
        public:
            std::optional<DeviceValue> query(std::string_view name) const override
            {
                if (name == K_DEVICE_KIND.name())
                {
                    return DeviceQuery<DeviceKind>::encode(DeviceKind::Gpu);
                }
                if (name == K_ASPECT_FP64.name())
                {
                    return DeviceValue(true);
                }
                return std::nullopt;
            }

            Result<std::unique_ptr<Context>> open_context() override
            {
                return Status::Unsupported;
            }
    };
} // namespace

TEST(Small_DeviceFlag, TellsTheKindFromTheDevicesKind)
{
    const SmallGpu device;
    EXPECT_TRUE(ask_flag(device, K_ASPECT_GPU).value());
    EXPECT_FALSE(ask_flag(device, K_ASPECT_CPU).value());
    EXPECT_FALSE(ask_flag(device, K_ASPECT_ACCELERATOR).value());
}

TEST(Small_DeviceFlag, SaysThatGraphsRunOnADeviceThatDoesNotKnowThem)
{
    const SmallGpu device;
    EXPECT_TRUE(ask_flag(device, K_ASPECT_GRAPH).value());
    EXPECT_TRUE(ask_flag(device, K_ASPECT_LIMITED_GRAPH).value());
}

TEST(Small_DeviceFlag, LeavesOtherQuestionsToTheDevice)
{
    const SmallGpu device;
    EXPECT_TRUE(ask_flag(device, K_ASPECT_FP64).value());
    EXPECT_EQ(ask_flag(device, K_ASPECT_FP16).status(), Status::Unsupported);
}

/**************************************************************************/
/* test_default_device.cpp                                                */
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
 * @file test_default_device.cpp
 * @brief Tests which kind of device a program gets when it names none.
 * @author Mustafa Garip
 * @see tests/runtime/device_selection/README.md
 */

#include <SushiSYCL/device_selection/default_device.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <vector>

using SushiSYCL::Runtime::default_device;
using SushiSYCL::Runtime::DeviceKind;

TEST(Small_DefaultDevice, PrefersAGpuThenAnAcceleratorThenTheCpu)
{
    constexpr DeviceKind K_CPU = DeviceKind::Cpu;
    constexpr DeviceKind K_GPU = DeviceKind::Gpu;
    constexpr DeviceKind K_ACCELERATOR = DeviceKind::Accelerator;
    EXPECT_EQ(default_device(std::vector{K_CPU, K_ACCELERATOR, K_GPU}), std::size_t{2});
    EXPECT_EQ(default_device(std::vector{K_CPU, K_ACCELERATOR}), std::size_t{1});
    EXPECT_EQ(default_device(std::vector{K_CPU}), std::size_t{0});
}

TEST(Small_DefaultDevice, TakesTheFirstOfTwoEqualKinds)
{
    EXPECT_EQ(default_device(std::vector{DeviceKind::Cpu, DeviceKind::Gpu, DeviceKind::Gpu}),
              std::size_t{1});
}

TEST(Small_DefaultDevice, HasNoChoiceAmongNoDevices)
{
    EXPECT_EQ(default_device({}), std::nullopt);
}

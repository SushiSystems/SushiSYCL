/**************************************************************************/
/* test_platform.cpp                                                      */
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
 * @file test_platform.cpp
 * @brief Tests which devices a platform has and what it says of itself.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/platform.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <unordered_set>
#include <vector>

#include <SushiSYCL/devices/device_selector.hpp>

using sycl::platform;

TEST(Medium_Platform, IsListedOnceWithTheDevicesThatNameIt)
{
    const std::vector<platform> platforms = platform::get_platforms();
    const std::unordered_set<platform> different(platforms.begin(), platforms.end());
    EXPECT_EQ(different.size(), platforms.size());
    for (const platform& listed : platforms)
    {
        const std::vector<sycl::device> devices = listed.get_devices();
        EXPECT_FALSE(devices.empty());
        EXPECT_TRUE(std::ranges::all_of(devices,
                                        [&listed](const sycl::device& device)
                                        {
                                            return device.get_platform() == listed;
                                        }));
    }
}

TEST(Medium_Platform, IsThatOfTheChosenDevice)
{
    EXPECT_EQ(platform(), sycl::device().get_platform());
    EXPECT_EQ(platform(sycl::cpu_selector_v), sycl::device(sycl::cpu_selector_v).get_platform());
}

TEST(Medium_Platform, SaysWhatItIs)
{
    const platform host(sycl::cpu_selector_v);
    EXPECT_FALSE(host.get_info<sycl::info::platform::name>().empty());
    EXPECT_EQ(host.get_info<sycl::info::platform::vendor>(), "Sushi Systems");
    EXPECT_EQ(host.get_backend(), sycl::backend::ext_sushisycl_host);
    EXPECT_TRUE(host.has(sycl::aspect::cpu));
    EXPECT_FALSE(host.has(sycl::aspect::gpu));
}

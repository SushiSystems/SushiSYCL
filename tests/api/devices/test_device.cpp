/**************************************************************************/
/* test_device.cpp                                                        */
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
 * @file test_device.cpp
 * @brief Tests how a program finds a device and tells two apart.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/device.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <vector>

#include <SushiSYCL/exceptions/exception.hpp>

using sycl::device;

TEST(Medium_Device, IsTheDefaultDeviceWithoutASelector)
{
    const device chosen;
    const std::vector<device> automatic = device::get_devices(sycl::info::device_type::automatic);
    EXPECT_EQ(automatic, std::vector<device>{chosen});
    const std::vector<device> all = device::get_devices();
    EXPECT_EQ(std::ranges::count(all, chosen), 1);
}

TEST(Medium_Device, IsTheOneTheSelectorRatesHighest)
{
    int rated = 0;
    const device chosen(
        [&rated](const device&)
        {
            ++rated;
            return rated;
        });
    EXPECT_EQ(chosen, device::get_devices().back());
}

TEST(Medium_Device, IsNotFoundWhenTheSelectorRefusesEachOne)
{
    try
    {
        const device chosen(
            [](const device&)
            {
                return -1;
            });
        FAIL() << "a device was chosen";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::runtime);
    }
}

TEST(Medium_Device, IsListedUnderItsTypeAlone)
{
    const std::vector<device> cpus = device::get_devices(sycl::info::device_type::cpu);
    ASSERT_FALSE(cpus.empty());
    EXPECT_TRUE(std::ranges::all_of(cpus, &device::is_cpu));
    EXPECT_TRUE(std::ranges::none_of(cpus, &device::is_gpu));
    EXPECT_TRUE(device::get_devices(sycl::info::device_type::custom).empty());
}

TEST(Medium_Device, EqualsItsCopiesAndHashesAsTheyDo)
{
    const device first;
    const device second;
    EXPECT_EQ(first, second);
    EXPECT_EQ(std::hash<device>()(first), std::hash<device>()(second));
}

TEST(Medium_Device, NamesTheBackendOfTheHost)
{
    const device cpu = device::get_devices(sycl::info::device_type::cpu).front();
    EXPECT_EQ(cpu.get_backend(), sycl::backend::ext_sushisycl_host);
}

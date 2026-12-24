/**************************************************************************/
/* test_device_filter.cpp                                                 */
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
 * @file test_device_filter.cpp
 * @brief Tests which devices each spelling of the filter admits.
 * @author Mustafa Garip
 * @see tests/runtime/device_selection/README.md
 */

#include <SushiSYCL/device_selection/device_filter.hpp>

#include <gtest/gtest.h>

#include <array>
#include <string>
#include <string_view>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

using SushiSYCL::Runtime::DeviceFilter;

namespace
{
    /// @brief Returns which of cuda:0, cuda:1 and host:0 the filter @p text admits.
    std::vector<std::string> admitted(std::string_view text)
    {
        const DeviceFilter filter = DeviceFilter::parse(text);
        std::vector<std::string> devices;
        if (filter.admits("cuda", 0))
        {
            devices.emplace_back("cuda:0");
        }
        if (filter.admits("cuda", 1))
        {
            devices.emplace_back("cuda:1");
        }
        if (filter.admits("host", 0))
        {
            devices.emplace_back("host:0");
        }
        return devices;
    }

    using Devices = std::vector<std::string>;
} // namespace

TEST(Small_DeviceFilter, AdmitsEveryDeviceWhenItIsEmpty)
{
    EXPECT_EQ(admitted(""), (Devices{"cuda:0", "cuda:1", "host:0"}));
    EXPECT_EQ(admitted("  "), (Devices{"cuda:0", "cuda:1", "host:0"}));
}

TEST(Small_DeviceFilter, AdmitsTheDevicesItNames)
{
    EXPECT_EQ(admitted("host"), Devices{"host:0"});
    EXPECT_EQ(admitted("cuda"), (Devices{"cuda:0", "cuda:1"}));
    EXPECT_EQ(admitted("cuda:1, host"), (Devices{"cuda:1", "host:0"}));
    EXPECT_EQ(admitted("hip"), Devices{});
}

TEST(Small_DeviceFilter, AdmitsTheBackendsOfTheDevicesItNames)
{
    const DeviceFilter filter = DeviceFilter::parse("cuda:7,host");
    EXPECT_TRUE(filter.admits_backend("cuda"));
    EXPECT_TRUE(filter.admits_backend("host"));
    EXPECT_FALSE(filter.admits_backend("hip"));
    EXPECT_TRUE(DeviceFilter::parse("").admits_backend("hip"));
}

TEST(Small_DeviceFilter, LeavesOutEachEntryItCannotReadWithOneLine)
{
    for (const std::string_view entry : std::array<std::string_view, 6>{
             "cuda:", "cuda:x", "cuda:1x", "cuda:-1", ":0", "cuda:99999999999"})
    {
        const SushiLog::LogCapture capture;
        EXPECT_EQ(admitted(std::string(entry) + ",host"), Devices{"host:0"}) << entry;
        EXPECT_EQ(capture.records().size(), 1U) << entry;
    }
}

TEST(Small_DeviceFilter, AdmitsNothingWhenItCannotReadAnyEntry)
{
    const SushiLog::LogCapture capture;
    EXPECT_EQ(admitted("cuda:x"), Devices{});
}

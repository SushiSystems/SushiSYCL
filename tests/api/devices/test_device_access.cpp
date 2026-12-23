/**************************************************************************/
/* test_device_access.cpp                                                 */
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
 * @file test_device_access.cpp
 * @brief Tests what the library answers a program about its devices.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/device_access.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns the device a program gets when it names none.
    DeviceHandle default_device()
    {
        DeviceHandle device = nullptr;
        EXPECT_EQ(find_default_device(device), Status::Ok);
        return device;
    }
} // namespace

TEST(Medium_DeviceAccess, FindsNoDeviceBehindTheLastOne)
{
    std::size_t count = 0;
    ASSERT_EQ(count_devices(count), Status::Ok);
    ASSERT_GE(count, 1U);
    DeviceHandle device = nullptr;
    EXPECT_EQ(device_at(count - 1, device), Status::Ok);
    EXPECT_NE(device, nullptr);
    EXPECT_EQ(device_at(count, device), Status::NoDevice);
}

TEST(Medium_DeviceAccess, WritesAsMuchOfATextAsThereIsRoomForAndTellsItsLength)
{
    char room[1000];
    std::size_t length = 0;
    ASSERT_EQ(ask_text(default_device(), "name", {room, sizeof(room)}, length), Status::Ok);
    ASSERT_GE(length, 2U);
    char first[2] = {'?', '?'};
    std::size_t same_length = 0;
    ASSERT_EQ(ask_text(default_device(), "name", {first, 1}, same_length), Status::Ok);
    EXPECT_EQ(same_length, length);
    EXPECT_EQ(first[0], room[0]);
    EXPECT_EQ(first[1], '?');
}

TEST(Medium_DeviceAccess, HasNoAnswerToAQuestionTheDeviceDoesNotKnow)
{
    bool flag = true;
    std::uint64_t number = 1;
    EXPECT_EQ(ask_flag(default_device(), "no such question", flag), Status::Unsupported);
    EXPECT_FALSE(flag);
    EXPECT_EQ(ask_number(default_device(), "no such question", number), Status::Unsupported);
    EXPECT_EQ(number, 0U);
}

TEST(Medium_DeviceAccess, WritesAsManyNumbersAsThereIsRoomForAndTellsTheirCount)
{
    std::uint64_t numbers[2] = {7, 7};
    std::size_t count = 0;
    ASSERT_EQ(ask_numbers(default_device(), "max_work_item_sizes", {numbers, 1}, count),
              Status::Ok);
    EXPECT_EQ(count, 3U);
    EXPECT_GE(numbers[0], 1U);
    EXPECT_NE(numbers[0], 7U);
    EXPECT_EQ(numbers[1], 7U);
    EXPECT_EQ(ask_numbers(default_device(), "no such question", {numbers, 2}, count),
              Status::Unsupported);
    EXPECT_EQ(count, 0U);
}

TEST(Medium_DeviceAccess, HasNoTextOfAPlatformThatIsNotThere)
{
    char room[8];
    std::size_t length = 0;
    EXPECT_EQ(read_platform_text(1000, PlatformText::Name, {room, sizeof(room)}, length),
              Status::NoDevice);
}

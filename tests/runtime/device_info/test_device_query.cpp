/**************************************************************************/
/* test_device_query.cpp                                                  */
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
 * @file test_device_query.cpp
 * @brief Tests that an answer keeps its value and its type across the plugin's boundary.
 * @author Mustafa Garip
 * @see tests/runtime/device_info/README.md
 */

#include <SushiSYCL/device_info/device_query.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <SushiSYCL/device_info/device_kind.hpp>

using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Expects @p value to come back from its encoded form.
    template <typename Value>
    void expect_round_trip(const Value& value)
    {
        EXPECT_EQ(DeviceQuery<Value>::decode(DeviceQuery<Value>::encode(value)), value);
    }
} // namespace

TEST(Small_DeviceQuery, ReturnsEveryKindOfAnswerUnchanged)
{
    expect_round_trip(true);
    expect_round_trip(std::uint64_t{1} << 40);
    expect_round_trip(std::string("NVIDIA GeForce"));
    expect_round_trip(std::vector<std::uint64_t>{16, 32});
    expect_round_trip(std::vector{std::byte{1}, std::byte{255}});
    expect_round_trip(DeviceKind::Gpu);
}

TEST(Small_DeviceQuery, RefusesAnAnswerOfAnotherType)
{
    EXPECT_EQ(DeviceQuery<bool>::decode(DeviceValue(std::uint64_t{1})), std::nullopt);
}

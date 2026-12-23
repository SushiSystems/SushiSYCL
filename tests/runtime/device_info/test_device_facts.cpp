/**************************************************************************/
/* test_device_facts.cpp                                                  */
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
 * @file test_device_facts.cpp
 * @brief Tests the table of device answers.
 * @author Mustafa Garip
 * @see tests/runtime/device_info/README.md
 */

#include <SushiSYCL/device_info/device_facts.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Asks these tests' question.
    constexpr DeviceQuery<std::uint64_t> K_UNITS{"units"};
} // namespace

TEST(Small_DeviceFacts, AnswersWithTheLastValueSet)
{
    DeviceFacts facts;
    facts.set(K_UNITS, std::uint64_t{4}).set(K_UNITS, std::uint64_t{80});
    EXPECT_EQ(facts.find("units"), DeviceValue(std::uint64_t{80}));
}

TEST(Small_DeviceFacts, AnswersAKeyOfTheSameNameFromAnotherBinary)
{
    DeviceFacts facts;
    facts.set(K_UNITS, std::uint64_t{4});
    const std::string name_elsewhere = "units";
    EXPECT_TRUE(facts.find(name_elsewhere).has_value());
}

TEST(Small_DeviceFacts, HasNoAnswerNobodySet)
{
    EXPECT_FALSE(DeviceFacts().find("units").has_value());
}

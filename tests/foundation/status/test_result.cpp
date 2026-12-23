/**************************************************************************/
/* test_result.cpp                                                        */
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
 * @file test_result.cpp
 * @brief Tests that a result holds either a value or the failure that took its place.
 * @author Mustafa Garip
 * @see tests/foundation/status/README.md
 */

#include <SushiSYCL/status/result.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <utility>

using SushiSYCL::Result;
using SushiSYCL::Status;

TEST(Small_Result, HoldsItsValueAndReportsOk)
{
    const Result<std::string> result = std::string("queue");
    ASSERT_TRUE(result);
    EXPECT_EQ(result.value(), "queue");
    EXPECT_EQ(result.status(), Status::Ok);
}

TEST(Small_Result, HoldsItsFailureWithoutAValue)
{
    const Result<std::string> result = Status::NoDevice;
    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.status(), Status::NoDevice);
}

TEST(Small_Result, HandsOverAValueThatOnlyMoves)
{
    Result<std::unique_ptr<int>> result = std::make_unique<int>(7);
    const std::unique_ptr<int> owned = std::move(result).value();
    ASSERT_NE(owned, nullptr);
    EXPECT_EQ(*owned, 7);
}

TEST(Medium_Result, BuiltFromOkEndsTheProgram)
{
    EXPECT_DEATH(static_cast<void>(Result<int>(Status::Ok)), "");
}

TEST(Medium_Result, AskedForAMissingValueEndsTheProgram)
{
    const Result<int> result = Status::NoDevice;
    EXPECT_DEATH(static_cast<void>(result.value()), "");
}

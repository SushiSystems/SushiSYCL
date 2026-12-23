/**************************************************************************/
/* test_final_data.cpp                                                    */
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
 * @file test_final_data.cpp
 * @brief Tests who gets the data of a buffer.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/final_data.hpp>

#include <gtest/gtest.h>

#include "kept_contents.hpp"

using SushiSYCL::Api::FinalData;

TEST(Small_FinalData, IsWantedAsLongAsTheProgramSaysSo)
{
    KeptContents kept;
    const FinalData data(kept.callbacks());
    EXPECT_TRUE(data.is_wanted());
    kept.is_wanted = false;
    EXPECT_FALSE(data.is_wanted());
    EXPECT_FALSE(FinalData().is_wanted());
}

TEST(Small_FinalData, StaysAwayWhenItIsNotEnabled)
{
    KeptContents kept;
    FinalData data(kept.callbacks());
    data.enable(false);
    EXPECT_FALSE(data.is_wanted());
    data.enable(true);
    EXPECT_TRUE(data.is_wanted());
}

TEST(Small_FinalData, WritesToTheObjectItHasNow)
{
    int source = 7;
    int first = 0;
    int second = 0;
    KeptContents old{&first, sizeof(int)};
    KeptContents now{&second, sizeof(int)};
    {
        FinalData data(old.callbacks());
        FinalData other(now.callbacks());
        data.swap(other);
        data.write(&source);
    }
    EXPECT_EQ(first, 0);
    EXPECT_EQ(second, 7);
    EXPECT_EQ(old.destroyed + now.destroyed, 2);
}

TEST(Small_FinalData, StaysDisabledWithANewObject)
{
    KeptContents kept;
    FinalData data;
    FinalData other(kept.callbacks());
    data.enable(false);
    data.swap(other);
    EXPECT_FALSE(data.is_wanted());
}

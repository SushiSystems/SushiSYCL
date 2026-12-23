/**************************************************************************/
/* test_share.cpp                                                         */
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
 * @file test_share.cpp
 * @brief Tests that a share is taken and given back once for each copy.
 * @author Mustafa Garip
 * @see tests/api/event_tickets/README.md
 */

#include <SushiSYCL/event_tickets/share.hpp>

#include <gtest/gtest.h>

#include <utility>

using SushiSYCL::Api::Share;

namespace
{
    /// @brief Counts the shares somebody has in it.
    struct Counted
    {
            int shares = 1;
    };

    /// @brief Counts up and down.
    struct Counting
    {
            static void retain(Counted& counted) noexcept
            {
                ++counted.shares;
            }

            static void release(Counted& counted) noexcept
            {
                --counted.shares;
            }
    };

    using CountedShare = Share<Counted, Counting>;
} // namespace

TEST(Small_Share, HoldsNothingAtFirst)
{
    const CountedShare none;
    const CountedShare copy = none;
    EXPECT_EQ(copy.get(), nullptr);
}

TEST(Small_Share, CountsItsCopiesAndNotItsMoves)
{
    Counted counted;
    {
        CountedShare first(&counted);
        const CountedShare copy = first;
        EXPECT_EQ(counted.shares, 2);
        const CountedShare moved = std::move(first);
        EXPECT_EQ(counted.shares, 2);
        EXPECT_EQ(moved.get(), &counted);
    }
    EXPECT_EQ(counted.shares, 0);
}

TEST(Small_Share, LetsGoOfTheObjectItReplaces)
{
    Counted first;
    Counted second;
    CountedShare share(&first);
    share = CountedShare(&second);
    EXPECT_EQ(first.shares, 0);
    EXPECT_EQ(second.shares, 1);
}

TEST(Small_Share, KeepsTheObjectWhenItIsGivenToItself)
{
    Counted counted;
    CountedShare share(&counted);
    const CountedShare& same = share;
    share = same;
    EXPECT_EQ(counted.shares, 1);
    EXPECT_EQ(share.get(), &counted);
}

TEST(Small_Share, LeavesTheShareToWhoeverItIsGivenUpTo)
{
    Counted counted;
    {
        CountedShare share(&counted);
        EXPECT_EQ(share.give_up(), &counted);
        EXPECT_EQ(share.get(), nullptr);
    }
    EXPECT_EQ(counted.shares, 1);
}

TEST(Small_Share, ReceivesAnObjectInPlaceOfItsOwn)
{
    Counted first;
    Counted second;
    {
        CountedShare share(&first);
        share.receive() = &second;
        EXPECT_EQ(first.shares, 0);
        EXPECT_EQ(share.get(), &second);
    }
    EXPECT_EQ(second.shares, 0);
}

/**************************************************************************/
/* test_held_commands.cpp                                                 */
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
 * @file test_held_commands.cpp
 * @brief Tests commands that wait for a point in their order.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#include <SushiSYCL/submission/held_commands.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <SushiSYCL/submission/issue_waiter.hpp>

#include "open_points.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Returns a command behind @p behind that writes @p number to @p list.
    HeldCommand listed(std::vector<int>& list, int number, std::optional<Mark> behind = {})
    {
        return {behind,
                [&list, number]
                {
                    list.push_back(number);
                },
                {}};
    }

    /// @brief Looks whether commands are held once a point has been issued.
    class HeldLook final : public IssueWaiter
    {
        public:
            /// @brief Looks at @p held.
            explicit HeldLook(const HeldCommands& held) noexcept : held_(held)
            {
            }

            void resume() noexcept override
            {
                seen = held_.is_held();
            }

            std::optional<bool> seen; /**< Holds what it saw. */

        private:
            const HeldCommands& held_;
    };
} // namespace

TEST(Small_HeldCommands, LeaveACommandToTheOwnerWhenNothingIsHeld)
{
    std::vector<int> list;
    const auto held = std::make_shared<HeldCommands>();
    EXPECT_FALSE(held->is_held());
    EXPECT_FALSE(held->join(listed(list, 1)));
    EXPECT_TRUE(list.empty());
}

TEST(Small_HeldCommands, GiveACommandAtOnceBehindAPointThatIsIssued)
{
    std::vector<int> list;
    const auto held = std::make_shared<HeldCommands>();
    HostPoint point = open_point();
    point.reach(Status::Ok);
    held->hold(listed(list, 1, point.mark()));
    EXPECT_EQ(list, std::vector<int>{1});
    EXPECT_FALSE(held->is_held());
}

TEST(Small_HeldCommands, KeepTheirOrderAndStopAtEachPoint)
{
    std::vector<int> list;
    const auto held = std::make_shared<HeldCommands>();
    HostPoint first = open_point();
    HostPoint second = open_point();
    held->hold(listed(list, 1, first.mark()));
    ASSERT_TRUE(held->join(listed(list, 2)));
    held->hold(listed(list, 3, second.mark()));
    ASSERT_TRUE(held->join(listed(list, 4)));
    EXPECT_TRUE(list.empty());
    first.reach(Status::Ok);
    EXPECT_EQ(list, (std::vector<int>{1, 2}));
    EXPECT_TRUE(held->is_held());
    second.reach(Status::Ok);
    EXPECT_EQ(list, (std::vector<int>{1, 2, 3, 4}));
    EXPECT_FALSE(held->is_held());
    held->wait_until_released();
}

TEST(Small_HeldCommands, AreNoLongerHeldForWhoeverWaitedForTheLastOne)
{
    std::vector<int> list;
    const auto held = std::make_shared<HeldCommands>();
    HostPoint point = open_point();
    const HostPoint last = open_point();
    HeldCommand command = listed(list, 1, point.mark());
    command.point = last.mark();
    held->hold(std::move(command));
    const auto look = std::make_shared<HeldLook>(*held);
    ASSERT_TRUE(last.mark().wake_when_issued(look));
    point.reach(Status::Ok);
    EXPECT_EQ(look->seen, false);
}

TEST(Small_HeldCommands, PassAPointThatIsIssuedBeforeItsTurn)
{
    std::vector<int> list;
    const auto held = std::make_shared<HeldCommands>();
    HostPoint first = open_point();
    HostPoint second = open_point();
    held->hold(listed(list, 1, first.mark()));
    held->hold(listed(list, 2, second.mark()));
    second.reach(Status::Ok);
    EXPECT_TRUE(list.empty());
    first.reach(Status::Ok);
    EXPECT_EQ(list, (std::vector<int>{1, 2}));
}

TEST(Small_HeldCommands, ListThePointsThatHoldThemBack)
{
    std::vector<int> list;
    const auto held = std::make_shared<HeldCommands>();
    HostPoint first = open_point();
    HostPoint second = open_point();
    held->hold(listed(list, 1, first.mark()));
    ASSERT_TRUE(held->join(listed(list, 2)));
    held->hold(listed(list, 3, second.mark()));
    std::vector<Mark> blockers;
    held->list_blockers(nullptr, blockers);
    EXPECT_EQ(blockers.size(), 2U);
    first.reach(Status::Ok);
    blockers.clear();
    held->list_blockers(nullptr, blockers);
    EXPECT_EQ(blockers.size(), 1U);
}

TEST(Small_HeldCommands, LetTheOwnerPassThem)
{
    std::vector<int> list;
    const auto held = std::make_shared<HeldCommands>();
    HostPoint point = open_point();
    held->hold(listed(list, 1, point.mark()));
    EXPECT_EQ(held->give_alone(
                  [&list]
                  {
                      list.push_back(2);
                      return 5;
                  }),
              5);
    point.reach(Status::Ok);
    EXPECT_EQ(list, (std::vector<int>{2, 1}));
}

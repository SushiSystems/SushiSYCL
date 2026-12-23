/**************************************************************************/
/* test_group_items.cpp                                                   */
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
 * @file test_group_items.cpp
 * @brief Tests which work-items one call of a kernel runs.
 * @author Mustafa Garip
 * @see tests/device/target_host/README.md
 */

#include <SushiSYCL/target_host/group_items.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <vector>

#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/group_context.hpp>

using SushiSYCL::WorkItemPlace;
using SushiSYCL::TargetHost::GroupContext;
using SushiSYCL::TargetHost::visit_group_items;

namespace
{
    /// @brief Returns the group 1 x 2 x 3 of 2 x 3 x 4 work-items.
    GroupContext test_group()
    {
        GroupContext context;
        context.group[0] = 1;
        context.group[1] = 2;
        context.group[2] = 3;
        context.local_range[0] = 2;
        context.local_range[1] = 3;
        context.local_range[2] = 4;
        context.item_count = 24;
        return context;
    }
} // namespace

TEST(Small_GroupItems, VisitWhatThreeNestedLoopsVisit)
{
    GroupContext context = test_group();
    std::vector<std::array<std::uint64_t, 3>> visited;
    visit_group_items(context,
                      [&visited](const WorkItemPlace& place)
                      {
                          EXPECT_EQ(place.group[0], 1U);
                          EXPECT_EQ(place.group[1], 2U);
                          EXPECT_EQ(place.group[2], 3U);
                          visited.push_back({place.local[0], place.local[1], place.local[2]});
                      });
    std::vector<std::array<std::uint64_t, 3>> expected;
    for (std::uint64_t slice = 0; slice < 2; ++slice)
    {
        for (std::uint64_t row = 0; row < 3; ++row)
        {
            for (std::uint64_t column = 0; column < 4; ++column)
            {
                expected.push_back({slice, row, column});
            }
        }
    }
    EXPECT_EQ(visited, expected);
}

TEST(Small_GroupItems, LeaveTheRestToTheBackendOnceOneWaits)
{
    GroupContext context = test_group();
    context.started = 5;
    int visits = 0;
    visit_group_items(context,
                      [&](const WorkItemPlace& place)
                      {
                          ++visits;
                          EXPECT_EQ(place.local[1], 1U);
                          EXPECT_EQ(place.local[2], 1U);
                          context.waiting = 1;
                      });
    EXPECT_EQ(visits, 1);
    EXPECT_EQ(context.started, 6U);
}

TEST(Small_GroupItems, StopWhenOthersWereStartedMeanwhile)
{
    GroupContext context = test_group();
    int visits = 0;
    visit_group_items(context,
                      [&](const WorkItemPlace&)
                      {
                          ++visits;
                          context.started = 9;
                      });
    EXPECT_EQ(visits, 1);
}

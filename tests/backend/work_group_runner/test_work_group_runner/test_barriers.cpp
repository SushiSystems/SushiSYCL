/**************************************************************************/
/* test_barriers.cpp                                                      */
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
 * @file test_barriers.cpp
 * @brief Tests how the work-items of a group take turns at barriers.
 * @author Mustafa Garip
 * @see tests/backend/work_group_runner/README.md
 */

#include <SushiSYCL/work_group_runner/work_group_runner.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/host_target.hpp>

#include "../group_runs.hpp"

using SushiSYCL::GroupScope;
using SushiSYCL::MemoryScope;
using SushiSYCL::WorkItemPlace;
using SushiSYCL::HostBackend::WorkGroupRunner;
using SushiSYCL::TargetHost::HostTarget;

namespace
{
    /// @brief Waits for the whole group.
    void wait_for_group()
    {
        HostTarget::barrier(GroupScope::WorkGroup, MemoryScope::WorkGroup);
    }

    /// @brief Waits for the sub-group.
    void wait_for_sub_group()
    {
        HostTarget::barrier(GroupScope::SubGroup, MemoryScope::SubGroup);
    }
} // namespace

TEST(Small_GroupBarriers, AreNotNeededToRunEachWorkItemOnce)
{
    WorkGroupRunner runner;
    std::vector<std::array<std::uint64_t, 4>> places;
    run_groups(runner, {{2, 3, 2}, 2},
               [&places](const WorkItemPlace& place)
               {
                   places.push_back(
                       {place.group[2], place.local[0], place.local[1], place.local[2]});
               });
    ASSERT_EQ(places.size(), 24U);
    EXPECT_TRUE(std::ranges::is_sorted(places));
    EXPECT_EQ(std::ranges::adjacent_find(places), places.end());
    EXPECT_EQ(places.back(), (std::array<std::uint64_t, 4>{1, 1, 2, 1}));
}

TEST(Small_GroupBarriers, HoldEachWorkItemUntilAllHaveCome)
{
    constexpr std::uint64_t K_SIZE = 100;
    WorkGroupRunner runner;
    int arrived = 0;
    std::vector<int> seen;
    run_groups(runner, {{1, 1, K_SIZE}, 3},
               [&](const WorkItemPlace&)
               {
                   for (int round = 0; round < 4; ++round)
                   {
                       ++arrived;
                       wait_for_group();
                       seen.push_back(arrived);
                       wait_for_group();
                   }
               });
    ASSERT_EQ(seen.size(), 3 * 4 * K_SIZE);
    for (std::uint64_t place = 0; place < seen.size(); ++place)
    {
        EXPECT_EQ(seen[place], static_cast<int>((place / K_SIZE + 1) * K_SIZE));
    }
}

TEST(Small_GroupBarriers, HoldASubGroupForItsOwnWorkItemsAlone)
{
    WorkGroupRunner runner;
    std::array<int, 2> arrived{};
    std::array<int, 2> mistakes{};
    run_groups(runner, {{1, 1, 40}},
               [&](const WorkItemPlace&)
               {
                   const std::uint32_t own = HostTarget::sub_group_id();
                   ++arrived[own];
                   wait_for_sub_group();
                   mistakes[own] +=
                       arrived[own] == static_cast<int>(HostTarget::sub_group_size()) ? 0 : 1;
               });
    EXPECT_EQ(arrived, (std::array<int, 2>{32, 8}));
    EXPECT_EQ(mistakes, (std::array<int, 2>{0, 0}));
}

TEST(Small_GroupBarriers, OfBothKindsCanTakeTurns)
{
    constexpr std::uint64_t K_SIZE = 70;
    WorkGroupRunner runner;
    std::vector<int> rounds(K_SIZE, 0);
    int mistakes = 0;
    run_groups(runner, {{1, 1, K_SIZE}, 2},
               [&](const WorkItemPlace& place)
               {
                   const std::uint64_t self = place.local[2];
                   const std::uint64_t neighbour =
                       self % 32 == 0 ? self + HostTarget::sub_group_size() - 1 : self - 1;
                   for (int round = 0; round < 3; ++round)
                   {
                       ++rounds[self];
                       wait_for_sub_group();
                       mistakes += rounds[self] == rounds[neighbour] ? 0 : 1;
                       wait_for_group();
                       mistakes += rounds[self] == rounds[(self + 33) % K_SIZE] ? 0 : 1;
                       wait_for_group();
                   }
               });
    EXPECT_EQ(mistakes, 0);
    EXPECT_EQ(std::ranges::count(rounds, 6), static_cast<std::ptrdiff_t>(K_SIZE));
}

TEST(Small_GroupBarriers, HoldAfterTheGroupsChangeTheirSize)
{
    WorkGroupRunner runner;
    for (const std::uint64_t size : {8U, 65U, 1U, 33U})
    {
        std::uint64_t arrived = 0;
        std::uint64_t complete = 0;
        run_groups(runner, {{1, size, 1}},
                   [&](const WorkItemPlace&)
                   {
                       ++arrived;
                       wait_for_group();
                       complete += arrived == size ? 1 : 0;
                   });
        EXPECT_EQ(complete, size);
    }
}

TEST(Small_GroupBarriers, KeepWhatAWorkItemHadOnItsStack)
{
    WorkGroupRunner runner;
    int mistakes = 0;
    run_groups(runner, {{1, 1, 64}},
               [&mistakes](const WorkItemPlace& place)
               {
                   std::array<std::uint64_t, 64> own{};
                   own.fill(place.local[2]);
                   wait_for_group();
                   mistakes += std::ranges::count(own, place.local[2]) == 64 ? 0 : 1;
               });
    EXPECT_EQ(mistakes, 0);
}

TEST(Medium_GroupBarriersDeathTest, EndTheProgramWhenAWorkItemNeverComes)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    WorkGroupRunner runner;
    const auto leave_one_out = [](const WorkItemPlace& place)
    {
        if (place.local[2] != 5)
        {
            wait_for_group();
        }
    };
    EXPECT_DEATH(run_groups(runner, {{1, 1, 8}}, leave_one_out), "wait at a barrier");
}

/**************************************************************************/
/* test_memory.cpp                                                        */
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
 * @file test_memory.cpp
 * @brief Tests the local memory of the groups a runner runs.
 * @author Mustafa Garip
 * @see tests/backend/work_group_runner/README.md
 */

#include <SushiSYCL/work_group_runner/work_group_runner.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <set>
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

TEST(Small_GroupMemory, OfTheLaunchIsSharedByAGroup)
{
    constexpr std::uint64_t K_SIZE = 40;
    WorkGroupRunner runner;
    std::uint64_t mistakes = 0;
    run_groups(runner, {{1, 1, K_SIZE}, 3, K_SIZE * sizeof(std::uint64_t)},
               [&mistakes](const WorkItemPlace& place)
               {
                   auto* const shared =
                       static_cast<std::uint64_t*>(HostTarget::dynamic_local_base());
                   const std::uint64_t self = place.local[2];
                   shared[self] = place.group[2] * 100 + self;
                   HostTarget::barrier(GroupScope::WorkGroup, MemoryScope::WorkGroup);
                   const std::uint64_t other = (self + 11) % K_SIZE;
                   mistakes += shared[other] == place.group[2] * 100 + other ? 0 : 1;
               });
    EXPECT_EQ(mistakes, 0U);
}

TEST(Small_GroupMemory, OfAKernelIsNewForEveryCallAndSharedByAGroup)
{
    WorkGroupRunner runner;
    std::array<std::set<void*>, 3> places;
    run_groups(runner, {{1, 1, 20}},
               [&places](const WorkItemPlace&)
               {
                   places[0].insert(HostTarget::static_local<100, 4>());
                   HostTarget::barrier(GroupScope::WorkGroup, MemoryScope::WorkGroup);
                   places[1].insert(HostTarget::static_local<100, 4>());
                   places[2].insert(HostTarget::static_local<64, 256>());
               });
    for (const std::set<void*>& place : places)
    {
        ASSERT_EQ(place.size(), 1U);
    }
    const auto* const first = static_cast<std::byte*>(*places[0].begin());
    const auto* const second = static_cast<std::byte*>(*places[1].begin());
    EXPECT_GE(std::max(first, second) - std::min(first, second), 100);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(*places[2].begin()) % 256, 0U);
}

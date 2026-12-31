/**************************************************************************/
/* test_exchanges.cpp                                                     */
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
 * @file test_exchanges.cpp
 * @brief Tests what the work-items of a group learn from each other.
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
#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/host_target.hpp>

#include "../group_runs.hpp"

using SushiSYCL::GroupScope;
using SushiSYCL::WorkItemPlace;
using SushiSYCL::HostBackend::WorkGroupRunner;
using SushiSYCL::TargetHost::HostTarget;

namespace
{
    /// @brief Counts the work-items of the groups here: two full sub-groups and one of 6.
    constexpr std::uint64_t K_EXCHANGE_SIZE = 70;

    /// @brief Combines two values so that their order shows in the result.
    struct InOrder
    {
            std::uint64_t operator()(std::uint64_t left, std::uint64_t right) const
            {
                return left * 31 + right;
            }
    };

    /// @brief Returns the numbers from @p first up to @p last combined from left to right, after
    /// @p start.
    std::uint64_t combined(std::uint64_t start, std::uint64_t first, std::uint64_t last)
    {
        std::uint64_t total = start;
        for (std::uint64_t number = first; number < last; ++number)
        {
            total = InOrder{}(total, number);
        }
        return total;
    }

    /// @brief Returns what @p kernel returns for each work-item of one group.
    template <typename Kernel>
    std::vector<std::uint64_t> results_of(const Kernel& kernel)
    {
        WorkGroupRunner runner;
        std::vector<std::uint64_t> results(K_EXCHANGE_SIZE);
        run_groups(runner, {{1, 1, K_EXCHANGE_SIZE}},
                   [&](const WorkItemPlace& place)
                   {
                       results[place.local[2]] = kernel(place.local[2]);
                   });
        return results;
    }
} // namespace

TEST(Small_GroupExchanges, ReduceInTheOrderOfTheWorkItems)
{
    const std::vector<std::uint64_t> results = results_of(
        [](std::uint64_t self)
        {
            return HostTarget::reduce(GroupScope::WorkGroup, self, InOrder{});
        });
    EXPECT_EQ(std::ranges::count(results, combined(0, 1, K_EXCHANGE_SIZE)),
              static_cast<std::ptrdiff_t>(K_EXCHANGE_SIZE));
}

TEST(Small_GroupExchanges, ReduceEachSubGroupAlone)
{
    const std::vector<std::uint64_t> results = results_of(
        [](std::uint64_t self)
        {
            return HostTarget::reduce(GroupScope::SubGroup, self, InOrder{});
        });
    EXPECT_EQ(results[0], combined(0, 1, 32));
    EXPECT_EQ(results[63], combined(32, 33, 64));
    EXPECT_EQ(results[64], combined(64, 65, 70));
}

TEST(Small_GroupExchanges, ScanUpToAndWithTheWorkItem)
{
    const std::vector<std::uint64_t> results = results_of(
        [](std::uint64_t self)
        {
            return HostTarget::inclusive_scan(GroupScope::WorkGroup, self, InOrder{});
        });
    for (std::uint64_t item = 0; item < K_EXCHANGE_SIZE; ++item)
    {
        EXPECT_EQ(results[item], combined(0, 1, item + 1)) << item;
    }
}

TEST(Small_GroupExchanges, ScanUpToTheWorkItemFromAFirstValue)
{
    const std::vector<std::uint64_t> results = results_of(
        [](std::uint64_t self)
        {
            return HostTarget::exclusive_scan(GroupScope::SubGroup, self, std::uint64_t{7},
                                              InOrder{});
        });
    EXPECT_EQ(results[0], 7U);
    EXPECT_EQ(results[31], combined(7, 0, 31));
    EXPECT_EQ(results[32], 7U);
    EXPECT_EQ(results[69], combined(7, 64, 69));
}

TEST(Small_GroupExchanges, SelectTheValueOfAnotherWorkItem)
{
    const std::vector<std::uint64_t> results = results_of(
        [](std::uint64_t self)
        {
            return HostTarget::select(GroupScope::WorkGroup, self * 3, K_EXCHANGE_SIZE - 1 - self);
        });
    for (std::uint64_t item = 0; item < K_EXCHANGE_SIZE; ++item)
    {
        EXPECT_EQ(results[item], (K_EXCHANGE_SIZE - 1 - item) * 3);
    }
}

TEST(Small_GroupExchanges, SelectTheOwnValueForAWorkItemThatDoesNotExist)
{
    const std::vector<std::uint64_t> results = results_of(
        [](std::uint64_t self)
        {
            return HostTarget::select(GroupScope::SubGroup, self,
                                      std::uint64_t{HostTarget::sub_group_size()} << 40U);
        });
    EXPECT_EQ(results[0], 0U);
    EXPECT_EQ(results[69], 69U);
}

TEST(Small_GroupExchanges, OfSeveralSizesInARowKeepTheirValuesApart)
{
    struct Wide
    {
            std::array<std::uint64_t, 9> numbers;
    };
    const std::vector<std::uint64_t> results = results_of(
        [](std::uint64_t self)
        {
            std::uint64_t mistakes = 0;
            for (std::uint64_t round = 0; round < 4; ++round)
            {
                const std::uint64_t other =
                    self / 32 * 32 + (self + 1) % 32 % HostTarget::sub_group_size();
                const std::uint64_t source = other % 32;
                const auto narrow = static_cast<std::uint8_t>(self + round);
                mistakes += HostTarget::select(GroupScope::SubGroup, narrow, source) ==
                                    static_cast<std::uint8_t>(other + round)
                                ? 0
                                : 1;
                Wide wide;
                wide.numbers.fill(self * 1000 + round);
                const Wide got = HostTarget::select(GroupScope::SubGroup, wide, source);
                mistakes += got.numbers.back() == other * 1000 + round ? 0 : 1;
                mistakes += HostTarget::reduce(GroupScope::WorkGroup, std::uint64_t{1},
                                               [](std::uint64_t left, std::uint64_t right)
                                               {
                                                   return left + right;
                                               }) == K_EXCHANGE_SIZE
                                ? 0
                                : 1;
            }
            return mistakes;
        });
    EXPECT_EQ(std::ranges::count(results, 0U), static_cast<std::ptrdiff_t>(K_EXCHANGE_SIZE));
}

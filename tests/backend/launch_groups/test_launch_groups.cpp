/**************************************************************************/
/* test_launch_groups.cpp                                                 */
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
 * @file test_launch_groups.cpp
 * @brief Tests the groups a GPU runs a launch in.
 * @author Mustafa Garip
 * @see tests/backend/launch_groups/README.md
 */

#include <SushiSYCL/launch_groups/launch_groups.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include <SushiSYCL/target_contract/gpu_range_group.hpp>

using SushiSYCL::Runtime::fitting_groups;
using SushiSYCL::Runtime::GridLimits;
using SushiSYCL::Runtime::is_within;
using SushiSYCL::Runtime::KernelLaunch;
using SushiSYCL::Runtime::launch_groups;
using SushiSYCL::Runtime::LaunchGroups;

namespace
{
    using Sizes = std::array<std::uint64_t, 3>;

    /// @brief Returns a launch over @p global in groups of @p local.
    KernelLaunch launch_over(Sizes global, Sizes local = {})
    {
        KernelLaunch launch;
        launch.global_range = global;
        launch.local_range = local;
        return launch;
    }
} // namespace

TEST(Small_LaunchGroups, KeepsTheGroupsTheCallerChose)
{
    const LaunchGroups groups = launch_groups(launch_over({4, 6, 32}, {2, 3, 16}));
    EXPECT_EQ(groups.counts, (Sizes{2, 2, 2}));
    EXPECT_EQ(groups.sizes, (Sizes{2, 3, 16}));
}

TEST(Small_LaunchGroups, CoversAPlainRangeWithFullGroupsOfOneDimension)
{
    // 10 x 100 = 1,000 items need four groups of 256.
    const LaunchGroups groups = launch_groups(launch_over({1, 10, 100}));
    EXPECT_EQ(groups.counts, (Sizes{1, 1, 4}));
    EXPECT_EQ(groups.sizes, (Sizes{1, 1, 256}));
}

TEST(Small_LaunchGroups, AddsNoGroupToARangeItsGroupsDivide)
{
    EXPECT_EQ(launch_groups(launch_over({1, 1, 512})).counts, (Sizes{1, 1, 2}));
}

TEST(Small_LaunchGroups, RunsASmallRangeInOneGroupOfItsSize)
{
    const LaunchGroups groups = launch_groups(launch_over({1, 1, 10}));
    EXPECT_EQ(groups.counts, (Sizes{1, 1, 1}));
    EXPECT_EQ(groups.sizes, (Sizes{1, 1, 10}));
}

TEST(Small_LaunchGroups, HaveNoWorkItemPastTheEndOfARangeThatFillsThem)
{
    for (const std::uint64_t items : {1, 255, 256, 257, 511, 512, 513})
    {
        const LaunchGroups groups = launch_groups(launch_over({1, 1, items}));
        EXPECT_EQ(SushiSYCL::fills_range_groups(items),
                  groups.counts[2] * groups.sizes[2] == items)
            << items;
    }
}

TEST(Small_LaunchGroups, IsEmptyForARangeWithoutItems)
{
    EXPECT_TRUE(launch_groups(launch_over({1, 0, 8})).is_empty());
    EXPECT_TRUE(launch_groups(launch_over({1, 0, 8}, {1, 1, 8})).is_empty());
    EXPECT_FALSE(launch_groups(launch_over({1, 1, 1})).is_empty());
}

TEST(Small_LaunchGroups, RefusesMoreGroupsThanADimensionTakes)
{
    const GridLimits limits{{65535, 65535, 0x7fffffff}, {~0ULL, ~0ULL, ~0ULL}};
    EXPECT_TRUE(is_within({{65535, 1, 1}, {1, 1, 1}}, limits));
    EXPECT_FALSE(is_within({{65536, 1, 1}, {1, 1, 1}}, limits));
}

TEST(Small_LaunchGroups, RefusesMoreItemsThanADimensionTakes)
{
    constexpr std::uint64_t K_LIMIT = 0xffffffff;
    const GridLimits limits{{K_LIMIT, K_LIMIT, K_LIMIT}, {K_LIMIT, K_LIMIT, K_LIMIT}};
    EXPECT_TRUE(is_within({{1, 1, 0xffffff}, {1, 1, 256}}, limits));
    EXPECT_FALSE(is_within({{1, 1, 0x1000000}, {1, 1, 256}}, limits));
}

namespace
{
    /// @brief Holds what CUDA takes.
    constexpr GridLimits K_CUDA_LIMITS{{65535, 65535, 0x7fffffff}, {~0ULL, ~0ULL, ~0ULL}};
} // namespace

TEST(Small_LaunchGroups, KeepsGroupsThatFitAsTheyAre)
{
    const auto groups = fitting_groups({{2, 65535, 70000}, {1, 2, 4}}, K_CUDA_LIMITS);
    ASSERT_TRUE(groups.has_value());
    EXPECT_EQ(groups->counts, (Sizes{2, 65535, 70000}));
}

TEST(Small_LaunchGroups, PutsTooManyGroupsOfASlowDimensionInTheLastOne)
{
    const auto groups = fitting_groups({{2, 65536, 5}, {1, 2, 4}}, K_CUDA_LIMITS);
    ASSERT_TRUE(groups.has_value());
    EXPECT_EQ(groups->counts, (Sizes{1, 1, 655360}));
    EXPECT_EQ(groups->sizes, (Sizes{1, 2, 4}));
}

TEST(Small_LaunchGroups, FindsNoPlaceForMoreGroupsThanTheLastDimensionTakes)
{
    EXPECT_FALSE(fitting_groups({{1, 65536, 32768}, {1, 1, 1}}, K_CUDA_LIMITS).has_value());
    EXPECT_FALSE(
        fitting_groups({{1ULL << 40U, 1ULL << 40U, 1}, {1, 1, 1}}, K_CUDA_LIMITS).has_value());
    const GridLimits few_items{{8, 8, 1000}, {~0ULL, ~0ULL, 4000}};
    EXPECT_TRUE(fitting_groups({{1, 100, 10}, {1, 1, 4}}, few_items).has_value());
    EXPECT_FALSE(fitting_groups({{1, 100, 10}, {1, 1, 8}}, few_items).has_value());
}

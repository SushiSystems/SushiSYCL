/**************************************************************************/
/* test_group_item.cpp                                                    */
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
 * @file test_group_item.cpp
 * @brief Tests the place of a work-item whose group the device counts in one dimension or in three.
 * @author Mustafa Garip
 * @see tests/direct/kernel_entry/README.md
 */

#include <SushiSYCL/kernel_entry/group_item.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <vector>

using Indices = std::array<std::uint64_t, 3>;
using SushiSYCL::WorkItemPlace;
using SushiSYCL::WorkSize;

namespace
{
    /// @brief Names the size of a launch and of its groups.
    struct GroupedShape
    {
            WorkSize global;
            WorkSize local;

            [[nodiscard]] WorkSize global_size() const
            {
                return global;
            }

            [[nodiscard]] WorkSize local_size() const
            {
                return local;
            }

            [[nodiscard]] WorkSize group_counts() const
            {
                return {{global.counts[0] / local.counts[0], global.counts[1] / local.counts[1],
                         global.counts[2] / local.counts[2]}};
            }
    };

    /// @brief Notes the group of the work-item it runs.
    struct NoteGroup
    {
            GroupedShape shape;
            std::vector<Indices>* noted;

            void operator()(const WorkItemPlace& place) const
            {
                EXPECT_EQ(place.local[2], 3U);
                noted->push_back({place.group[0], place.group[1], place.group[2]});
            }
    };

    /// @brief Launches 2 by 3 by 4 groups of 1 by 2 by 8 work-items.
    constexpr GroupedShape K_VOLUME{{{2, 6, 32}}, {{1, 2, 8}}};

    /// @brief Returns the group that a work-item of @p shape finds when the device names @p group.
    Indices group_found(const GroupedShape& shape, Indices group)
    {
        std::vector<Indices> noted;
        SushiSYCL::run_group_item(NoteGroup{shape, &noted},
                                  WorkItemPlace{{group[0], group[1], group[2]}, {0, 1, 3}});
        return noted.at(0);
    }
} // namespace

TEST(Small_GroupItem, KeepsAGroupTheDeviceCountsInThreeDimensions)
{
    EXPECT_EQ(group_found(K_VOLUME, {0, 0, 0}), (Indices{0, 0, 0}));
    EXPECT_EQ(group_found(K_VOLUME, {1, 2, 3}), (Indices{1, 2, 3}));
}

TEST(Small_GroupItem, FindsTheIndicesInTheNumberOfAGroup)
{
    EXPECT_EQ(group_found(K_VOLUME, {0, 0, 3}), (Indices{0, 0, 3}));
    EXPECT_EQ(group_found(K_VOLUME, {0, 0, 4}), (Indices{0, 1, 0}));
    EXPECT_EQ(group_found(K_VOLUME, {0, 0, 11}), (Indices{0, 2, 3}));
    EXPECT_EQ(group_found(K_VOLUME, {0, 0, 12}), (Indices{1, 0, 0}));
    EXPECT_EQ(group_found(K_VOLUME, {0, 0, 23}), (Indices{1, 2, 3}));
}

TEST(Small_GroupItem, KeepsTheGroupsOfOneLine)
{
    constexpr GroupedShape K_LINE{{{1, 1, 4096}}, {{1, 1, 8}}};
    EXPECT_EQ(group_found(K_LINE, {0, 0, 511}), (Indices{0, 0, 511}));
}

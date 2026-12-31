/**************************************************************************/
/* test_numbered_range.cpp                                                */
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
 * @file test_numbered_range.cpp
 * @brief Tests which indices the number of a work-item stands for.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/numbered_range.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <vector>

using SushiSYCL::NumberedRange;
using SushiSYCL::WorkSize;

using Indices = std::array<std::uint64_t, 3>;

namespace
{
    /// @brief Returns the three indices of the work-item numbered @p item.
    template <int Dimensions>
    Indices indices_of(const NumberedRange<Dimensions>& range, std::uint64_t item)
    {
        const SushiSYCL::ItemIndices indices = range.indices_of(item);
        return {indices.slice, indices.row, indices.column};
    }
} // namespace

TEST(Small_NumberedRange, CountsTheLastDimensionFirst)
{
    const NumberedRange<3> range(WorkSize{{2, 2, 3}});
    std::vector<Indices> found;
    for (std::uint64_t item = 0; item < range.item_count(); ++item)
    {
        found.push_back(indices_of(range, item));
    }
    const std::vector<Indices> expected = {{0, 0, 0}, {0, 0, 1}, {0, 0, 2}, {0, 1, 0},
                                           {0, 1, 1}, {0, 1, 2}, {1, 0, 0}, {1, 0, 1},
                                           {1, 0, 2}, {1, 1, 0}, {1, 1, 1}, {1, 1, 2}};
    EXPECT_EQ(found, expected);
}

TEST(Small_NumberedRange, LeavesTheIndicesOfMissingDimensionsAtZero)
{
    EXPECT_EQ(indices_of(NumberedRange<2>(WorkSize{{1, 4, 10}}), 37), (Indices{0, 3, 7}));
    EXPECT_EQ(indices_of(NumberedRange<1>(WorkSize{{1, 1, 40}}), 37), (Indices{0, 0, 37}));
}

TEST(Small_NumberedRange, KeepsIndicesPastThirtyTwoBits)
{
    const std::uint64_t columns = std::uint64_t{1} << 33U;
    const NumberedRange<3> range(WorkSize{{2, 3, columns}});
    EXPECT_EQ(indices_of(range, 5 * columns + 7), (Indices{1, 2, 7}));
    EXPECT_EQ(indices_of(range, range.item_count() - 1), (Indices{1, 2, columns - 1}));
}

TEST(Small_NumberedRange, FindsTheLastItemOnBothSidesOfThirtyTwoBits)
{
    const std::uint64_t half = std::uint64_t{1} << 31U;
    EXPECT_EQ(indices_of(NumberedRange<2>(WorkSize{{1, 2, half - 1}}), 2 * half - 3),
              (Indices{0, 1, half - 2}));
    EXPECT_EQ(indices_of(NumberedRange<2>(WorkSize{{1, 2, half}}), 2 * half - 1),
              (Indices{0, 1, half - 1}));
}

static_assert(NumberedRange<2>(WorkSize{{1, 4, 10}}).size().counts[1] == 4);
static_assert(NumberedRange<2>(WorkSize{{1, 4, 10}}).item_count() == 40);
static_assert(NumberedRange<2>(WorkSize{{1, 0, 10}}).item_count() == 0);

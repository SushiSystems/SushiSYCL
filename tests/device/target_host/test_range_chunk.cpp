/**************************************************************************/
/* test_range_chunk.cpp                                                   */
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
 * @file test_range_chunk.cpp
 * @brief Tests that the loop over a chunk visits its items in counting order.
 * @author Mustafa Garip
 * @see tests/device/target_host/README.md
 */

#include <SushiSYCL/target_host/range_chunk.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

using SushiSYCL::TargetHost::RangeChunk;

namespace
{
    /// @brief Holds the three indices of an item.
    using Item = std::array<std::uint64_t, 3>;

    /// @brief Lists the items of @p range as three nested loops give them.
    std::vector<Item> items_of(const Item& range)
    {
        std::vector<Item> items;
        for (std::uint64_t slice = 0; slice < range[0]; ++slice)
        {
            for (std::uint64_t row = 0; row < range[1]; ++row)
            {
                for (std::uint64_t column = 0; column < range[2]; ++column)
                {
                    items.push_back({slice, row, column});
                }
            }
        }
        return items;
    }

    /// @brief Lists the items the chunk of @p range from @p first to @p last visits.
    std::vector<Item> visited(const Item& range, std::uint64_t first, std::uint64_t last)
    {
        std::vector<Item> items;
        SushiSYCL::TargetHost::visit_chunk(
            RangeChunk{{range[0], range[1], range[2]}, first, last},
            [&items](std::uint64_t slice, std::uint64_t row, std::uint64_t column)
            {
                items.push_back({slice, row, column});
            });
        return items;
    }
} // namespace

TEST(Small_RangeChunk, VisitsTheItemsOfEveryPartOfARangeInOrder)
{
    constexpr Item K_RANGE{2, 3, 4};
    const std::vector<Item> all = items_of(K_RANGE);
    for (std::uint64_t first = 0; first <= all.size(); ++first)
    {
        for (std::uint64_t last = first; last <= all.size(); ++last)
        {
            const std::vector<Item> expected(all.begin() + static_cast<std::ptrdiff_t>(first),
                                             all.begin() + static_cast<std::ptrdiff_t>(last));
            EXPECT_EQ(visited(K_RANGE, first, last), expected) << first << " to " << last;
        }
    }
}

TEST(Small_RangeChunk, CountsPastWhatFitsIn32Bits)
{
    constexpr std::uint64_t K_ROWS = 3'000'000'000;
    EXPECT_EQ(visited({1, K_ROWS, 2}, 2 * K_ROWS - 1, 2 * K_ROWS),
              (std::vector<Item>{{0, K_ROWS - 1, 1}}));
}

/**************************************************************************/
/* test_range_item.cpp                                                    */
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
 * @file test_range_item.cpp
 * @brief Tests which item of a range a work-item of a device runs.
 * @author Mustafa Garip
 * @see tests/direct/kernel_entry/README.md
 */

#include <SushiSYCL/kernel_entry/range_item.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <vector>

#include <SushiSYCL/commands/item_indices.hpp>
#include <SushiSYCL/commands/work_size.hpp>

using Indices = std::array<std::uint64_t, 3>;

namespace
{
    /// @brief Numbers the items of a range, those of the last dimension first.
    struct SizedShape
    {
            SushiSYCL::WorkSize size;

            [[nodiscard]] std::uint64_t item_count() const
            {
                return size.item_count();
            }

            [[nodiscard]] SushiSYCL::ItemIndices indices_of(std::uint64_t item) const
            {
                const std::uint64_t line = item / size.counts[2];
                return {line / size.counts[1], line % size.counts[1], item % size.counts[2]};
            }
    };

    /// @brief Notes the indices of the item it runs.
    struct NoteIndices
    {
            SizedShape shape;
            std::vector<Indices>* noted;

            void operator()(std::uint64_t slice, std::uint64_t row, std::uint64_t column) const
            {
                noted->push_back({slice, row, column});
            }
    };

    /// @brief Returns the indices that @p work_items work-items of a launch of @p size note.
    std::vector<Indices> indices_of(SushiSYCL::WorkSize size, std::uint64_t work_items)
    {
        std::vector<Indices> noted;
        const NoteIndices argument{{size}, &noted};
        for (std::uint64_t item = 0; item < work_items; ++item)
        {
            SushiSYCL::run_range_item<SushiSYCL::RangeEnd::Passed>(argument, item);
        }
        return noted;
    }
} // namespace

TEST(Small_RangeItem, CountsThroughAVolumeWithTheLastDimensionFastest)
{
    const std::vector<Indices> noted = indices_of({{2, 2, 3}}, 12);
    const std::vector<Indices> expected = {{0, 0, 0}, {0, 0, 1}, {0, 0, 2}, {0, 1, 0},
                                           {0, 1, 1}, {0, 1, 2}, {1, 0, 0}, {1, 0, 1},
                                           {1, 0, 2}, {1, 1, 0}, {1, 1, 1}, {1, 1, 2}};
    EXPECT_EQ(noted, expected);
}

TEST(Small_RangeItem, CountsThroughAPlane)
{
    const std::vector<Indices> expected = {{0, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0, 1, 1}};
    EXPECT_EQ(indices_of({{1, 2, 2}}, 4), expected);
}

TEST(Small_RangeItem, RunsNothingPastTheEndOfTheRange)
{
    const std::vector<Indices> expected = {{0, 0, 0}, {0, 0, 1}, {0, 0, 2}};
    EXPECT_EQ(indices_of({{1, 1, 3}}, 256), expected);
}

TEST(Small_RangeItem, RunsEveryItemOfALaunchThatHasNonePastTheEnd)
{
    std::vector<Indices> noted;
    for (std::uint64_t item = 0; item < 2; ++item)
    {
        SushiSYCL::run_range_item<SushiSYCL::RangeEnd::Met>(NoteIndices{{{{1, 1, 2}}}, &noted},
                                                            item);
    }
    EXPECT_EQ(noted, (std::vector<Indices>{{0, 0, 0}, {0, 0, 1}}));
}

TEST(Small_RangeItem, KeepsIndicesPastThirtyTwoBits)
{
    const std::uint64_t columns = std::uint64_t{1} << 33U;
    std::vector<Indices> noted;
    SushiSYCL::run_range_item<SushiSYCL::RangeEnd::Passed>(
        NoteIndices{{{{1, 3, columns}}}, &noted}, 2 * columns + 7);
    EXPECT_EQ(noted, (std::vector<Indices>{{0, 2, 7}}));
}

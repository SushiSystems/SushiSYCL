/**************************************************************************/
/* test_shuffle_groups.cpp                                                */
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
 * @file test_shuffle_groups.cpp
 * @brief Tests that shuffles combine the values of a group in the order of its work-items.
 * @author Mustafa Garip
 * @see tests/device/shuffle_groups/README.md
 */

#include <SushiSYCL/shuffle_groups/shuffle_groups.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include <SushiSYCL/target_contract/group_scope.hpp>

#include "one_group.hpp"
#include "shuffled_host.hpp"

using SushiSYCL::GroupScope;

namespace
{
    /// @brief Counts the work-items of a full sub-group of the host.
    constexpr std::uint64_t K_LANES = 32;

    /// @brief Names the neighbours a value stands for, in 6 bytes whose last word is half used.
    struct Neighbours
    {
            std::uint16_t first;
            std::uint16_t last;
            std::uint16_t is_whole;
    };

    /// @brief Joins two runs; the result is whole only if the right one follows the left one.
    struct Join
    {
            Neighbours operator()(const Neighbours& left, const Neighbours& right) const
            {
                const bool follows = left.last + 1 == right.first;
                return {left.first, right.last,
                        static_cast<std::uint16_t>(follows && left.is_whole != 0 &&
                                                   right.is_whole != 0)};
            }
    };

    /// @brief Returns the run that holds @p item alone.
    Neighbours run_of(std::uint64_t item)
    {
        return {static_cast<std::uint16_t>(item), static_cast<std::uint16_t>(item), 1};
    }

    /// @brief Expects @p run to hold each item from @p first to @p last once, in order.
    void expect_run(const Neighbours& run, std::uint64_t first, std::uint64_t last)
    {
        EXPECT_EQ(run.first, first);
        EXPECT_EQ(run.last, last);
        EXPECT_EQ(run.is_whole, 1U);
    }

    /// @brief Runs each test in a group of one work-item, of a part of a sub-group, of a full one,
    /// of a power of two and of a last sub-group with 6.
    class Small_ShuffleGroups : public ::testing::TestWithParam<std::uint64_t>
    {
    };

    INSTANTIATE_TEST_SUITE_P(Sizes, Small_ShuffleGroups, ::testing::Values(1, 5, 32, 64, 70, 256));
} // namespace

TEST_P(Small_ShuffleGroups, ReduceJoinsTheWorkGroupInOrder)
{
    const std::vector<Neighbours> runs = results_in_group(
        GetParam(),
        [](std::uint64_t item)
        {
            return ShuffledHost::reduce(GroupScope::WorkGroup, run_of(item), Join{});
        });
    for (const Neighbours& run : runs)
    {
        expect_run(run, 0, GetParam() - 1);
    }
}

TEST_P(Small_ShuffleGroups, ReduceJoinsEachSubGroupInOrder)
{
    const std::vector<Neighbours> runs = results_in_group(
        GetParam(),
        [](std::uint64_t item)
        {
            return ShuffledHost::reduce(GroupScope::SubGroup, run_of(item), Join{});
        });
    for (std::uint64_t item = 0; item < runs.size(); ++item)
    {
        const std::uint64_t first = item / K_LANES * K_LANES;
        const std::uint64_t end = first + K_LANES;
        expect_run(runs[item], first, (end < runs.size() ? end : runs.size()) - 1);
    }
}

TEST_P(Small_ShuffleGroups, AnyIsTrueForTheWholeWorkGroupOfOneWorkItem)
{
    const std::uint64_t last = GetParam() - 1;
    const std::vector<int> answers = results_in_group(
        GetParam(),
        [last](std::uint64_t item)
        {
            const bool has_last = ShuffledHost::any(GroupScope::WorkGroup, item == last);
            const bool has_next = ShuffledHost::any(GroupScope::WorkGroup, item == last + 1);
            return has_last && !has_next ? 1 : 0;
        });
    EXPECT_EQ(answers, std::vector<int>(GetParam(), 1));
}

TEST_P(Small_ShuffleGroups, AnyIsTrueForTheSubGroupOfOneWorkItemAlone)
{
    const std::uint64_t last = GetParam() - 1;
    const std::vector<int> answers = results_in_group(
        GetParam(),
        [last](std::uint64_t item)
        {
            const bool has_last = ShuffledHost::any(GroupScope::SubGroup, item == last);
            return has_last == (item / K_LANES == last / K_LANES) ? 1 : 0;
        });
    EXPECT_EQ(answers, std::vector<int>(GetParam(), 1));
}

TEST_P(Small_ShuffleGroups, InclusiveScanEndsAtTheWorkItem)
{
    const std::vector<Neighbours> runs = results_in_group(
        GetParam(),
        [](std::uint64_t item)
        {
            return ShuffledHost::inclusive_scan(GroupScope::WorkGroup, run_of(item), Join{});
        });
    for (std::uint64_t item = 0; item < runs.size(); ++item)
    {
        expect_run(runs[item], 0, item);
    }
}

TEST_P(Small_ShuffleGroups, ExclusiveScanStartsWithTheFirstValueAndEndsBeforeTheWorkItem)
{
    const std::vector<Neighbours> runs =
        results_in_group(GetParam(),
                         [](std::uint64_t item)
                         {
                             return ShuffledHost::exclusive_scan(
                                 GroupScope::WorkGroup, run_of(item + 1), run_of(0), Join{});
                         });
    for (std::uint64_t item = 0; item < runs.size(); ++item)
    {
        expect_run(runs[item], 0, item);
    }
}

TEST_P(Small_ShuffleGroups, SelectReturnsTheValueOfTheChosenWorkItem)
{
    const std::uint64_t chosen = GetParam() * 3 / 4;
    const std::vector<Neighbours> runs = results_in_group(
        GetParam(),
        [chosen](std::uint64_t item)
        {
            return ShuffledHost::select(GroupScope::WorkGroup, run_of(item), chosen);
        });
    for (const Neighbours& run : runs)
    {
        expect_run(run, chosen, chosen);
    }
}

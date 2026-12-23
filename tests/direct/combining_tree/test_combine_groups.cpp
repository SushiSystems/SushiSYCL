/**************************************************************************/
/* test_combine_groups.cpp                                                */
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
 * @file test_combine_groups.cpp
 * @brief Tests that the values of all groups meet once and in order.
 * @author Mustafa Garip
 * @see tests/direct/combining_tree/README.md
 */

#include <SushiSYCL/combining_tree/combine_groups.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <numeric>
#include <random>
#include <thread>
#include <vector>

using SushiSYCL::combining_scratch;
using SushiSYCL::ScratchSize;

namespace
{
    /// @brief Holds the groups from `first` to `last`, as long as none was left out or came late.
    struct Run
    {
            std::uint64_t first;   /**< Numbers the first group. */
            std::uint64_t last;    /**< Numbers the last group. */
            bool is_whole = false; /**< Says whether every group between them is here, in order. */
    };

    /// @brief Joins two runs that follow each other.
    Run join(const Run& earlier, const Run& later)
    {
        return {earlier.first, later.last,
                earlier.is_whole && later.is_whole && earlier.last + 1 == later.first};
    }

    /// @brief Is the memory a number of groups meet in.
    class Meeting
    {
        public:
            explicit Meeting(std::uint64_t groups) : groups_(groups)
            {
                const ScratchSize size = combining_scratch<Run>(groups);
                counters_.resize(size.counters, 0);
                values_.resize(size.bytes / sizeof(Run));
            }

            /// @brief Brings the value of @p group.
            void bring(std::uint64_t group)
            {
                SushiSYCL::combine_groups({counters_.data(), values_.data()}, groups_, group,
                                          Run{group, group, true}, &join,
                                          [this](const Run& total)
                                          {
                                              total_ = total;
                                              ++ends_;
                                          });
            }

            /// @brief Returns whether all groups met @p times times, and in order.
            [[nodiscard]] bool met(int times) const
            {
                return ends_ == times && total_.is_whole && total_.first == 0 &&
                       total_.last == groups_ - 1;
            }

            /// @brief Returns whether every counter is at 0.
            [[nodiscard]] bool is_reset() const
            {
                return std::ranges::count(counters_, 0U) == std::ssize(counters_);
            }

        private:
            std::uint64_t groups_;
            std::vector<std::uint32_t> counters_;
            std::vector<Run> values_;
            Run total_{};
            int ends_ = 0;
    };
} // namespace

/// @brief Runs over numbers of groups around the sizes of a node.
class Small_CombineGroups : public testing::TestWithParam<std::uint64_t>
{
};

TEST_P(Small_CombineGroups, KeepsTheOrderOfTheGroupsWhoeverComesLast)
{
    std::vector<std::uint64_t> arrivals(GetParam());
    std::iota(arrivals.begin(), arrivals.end(), std::uint64_t{0});
    std::ranges::shuffle(arrivals, std::mt19937(20261223));
    Meeting meeting(GetParam());
    std::ranges::for_each(arrivals,
                          [&meeting](std::uint64_t group)
                          {
                              meeting.bring(group);
                          });
    EXPECT_TRUE(meeting.met(1));
    EXPECT_TRUE(meeting.is_reset());
}

INSTANTIATE_TEST_SUITE_P(Groups, Small_CombineGroups,
                         testing::Values(1, 2, 32, 33, 64, 1024, 1025, 40000));

TEST(Small_CombiningScratch, IsOneValuePerNodeBelowTheTop)
{
    constexpr ScratchSize K_ONE = combining_scratch<double>(1);
    constexpr ScratchSize K_THREE_LEVELS = combining_scratch<double>(1025);
    EXPECT_EQ(K_ONE.counters + K_ONE.bytes, 0U);
    EXPECT_EQ(K_THREE_LEVELS.counters, 33U + 2U + 1U);
    EXPECT_EQ(K_THREE_LEVELS.bytes, (1025U + 33U + 2U) * sizeof(double));
}

TEST(Medium_CombineGroups, EndsOnceWhenThreadsMeet)
{
    constexpr std::uint64_t K_GROUPS = 1500;
    constexpr int K_ROUNDS = 50;
    Meeting meeting(K_GROUPS);
    for (int round = 1; round <= K_ROUNDS; ++round)
    {
        std::atomic<std::uint64_t> next = 0;
        const auto bring_some = [&meeting, &next]
        {
            for (std::uint64_t group = next++; group < K_GROUPS; group = next++)
            {
                meeting.bring(group);
            }
        };
        {
            const std::jthread first(bring_some);
            const std::jthread second(bring_some);
            const std::jthread third(bring_some);
        }
        ASSERT_TRUE(meeting.met(round));
    }
}

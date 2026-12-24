/**************************************************************************/
/* test_reductions.cpp                                                    */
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
 * @file test_reductions.cpp
 * @brief Tests kernels with reductions on a queue.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/group_algorithms/group_barrier.hpp>
#include <SushiSYCL/kernel_bundles/kernel_id.hpp>
#include <SushiSYCL/memory_spaces/local_accessor.hpp>
#include <SushiSYCL/reduction/reduction.hpp>
#include <SushiSYCL/reduction/span_reduction.hpp>

#include "language_mode.hpp"

using sycl::property::reduction::initialize_to_identity;

/// @brief Names a kernel.
class NamedQueueReduction;

namespace
{
    /// @brief Holds a number and where it was found.
    struct Peak
    {
            int number;        /**< Holds the number. */
            std::size_t place; /**< Says where it is. */
    };

    /// @brief Keeps the larger number, and the earlier one of two equal ones.
    struct KeepPeak
    {
            constexpr Peak operator()(const Peak& earlier, const Peak& later) const
            {
                return earlier.number < later.number ? later : earlier;
            }
    };

    /// @brief Adds up the indices of a range.
    struct AddsIndices
    {
            template <typename Reducer>
            void operator()(sycl::id<1> index, Reducer& total) const
            {
                total += index[0];
            }
    };
} // namespace

TEST(Medium_QueueReductions, SY_IN_MODE(AddToWhatTheVariableHolds))
{
    constexpr std::size_t K_COUNT = 100003;
    sycl::queue queue;
    std::uint64_t sum = 7;
    queue
        .parallel_for<NamedQueueReduction>(sycl::range<1>(K_COUNT),
                                           sycl::reduction(&sum, sycl::plus<>()),
                                           [](sycl::id<1> index, auto& total)
                                           {
                                               total += index[0];
                                           })
        .wait();
    EXPECT_EQ(sum, 7 + std::uint64_t{K_COUNT} * (K_COUNT - 1) / 2);
}

TEST(Medium_QueueReductions, SY_IN_MODE(FinishSeveralVariablesInOneKernel))
{
    sycl::queue queue;
    long sum = 1000;
    int most = 1000;
    int least = 1000;
    queue
        .parallel_for(sycl::range<2>(300, 70),
                      sycl::reduction(&sum, sycl::plus<>(), initialize_to_identity()),
                      sycl::reduction(&most, sycl::maximum<>(), initialize_to_identity()),
                      sycl::reduction(&least, sycl::minimum<>()),
                      [](sycl::item<2> item, auto& total, auto& largest, auto& smallest)
                      {
                          const int number =
                              static_cast<int>(item[0]) - 2 * static_cast<int>(item[1]);
                          ++total;
                          largest.combine(number);
                          smallest.combine(number);
                      })
        .wait();
    EXPECT_EQ(sum, 21000);
    EXPECT_EQ(most, 299);
    EXPECT_EQ(least, -138);
}

TEST(Medium_QueueReductions, SY_IN_MODE(CombineTheGroupsOfAnNdRange))
{
    constexpr std::size_t K_COUNT = 60 * 1000;
    sycl::queue queue;
    Peak peak{-1, 0};
    double sum = 0.5;
    queue
        .parallel_for(sycl::nd_range<2>({60, 1000}, {4, 10}), sycl::reduction(&peak, KeepPeak()),
                      sycl::reduction(&sum, sycl::plus<>()),
                      [](sycl::nd_item<2> item, auto& largest, auto& total)
                      {
                          const std::size_t place = item.get_global_linear_id();
                          sycl::group_barrier(item.get_group());
                          largest.combine({static_cast<int>(place * 7919 % K_COUNT), place});
                          total += 1;
                      })
        .wait();
    // 7919 and the count share no factor, so one place alone gives the largest rest.
    EXPECT_EQ(peak.number, static_cast<int>(K_COUNT) - 1);
    EXPECT_EQ(peak.place * 7919 % K_COUNT, K_COUNT - 1);
    EXPECT_EQ(sum, 60000.5);
}

TEST(Medium_QueueReductions, SY_IN_MODE(CountInEachVariableOfASpan))
{
    constexpr std::size_t K_COUNT = 10000;
    constexpr std::size_t K_BINS = 100;
    sycl::queue queue;
    std::array<std::uint64_t, K_BINS> over_range{};
    std::array<std::uint64_t, K_BINS> over_groups{};
    int calls = 0;
    queue
        .parallel_for(sycl::range<1>(K_COUNT),
                      sycl::reduction(sycl::span(over_range), sycl::plus<>()),
                      [](sycl::id<1> index, auto& bins)
                      {
                          ++bins[index[0] % K_BINS];
                      })
        .wait();
    queue
        .parallel_for(sycl::nd_range<1>(K_COUNT, 20),
                      sycl::reduction(sycl::span(over_groups), sycl::plus<>()),
                      sycl::reduction(&calls, sycl::plus<>()),
                      [](sycl::nd_item<1> item, auto& bins, auto& total)
                      {
                          bins[item.get_global_id(0) % K_BINS] += 2;
                          ++total;
                      })
        .wait();
    std::array<std::uint64_t, K_BINS> expected{};
    expected.fill(K_COUNT / K_BINS);
    EXPECT_EQ(over_range, expected);
    expected.fill(2 * K_COUNT / K_BINS);
    EXPECT_EQ(over_groups, expected);
    EXPECT_EQ(calls, static_cast<int>(K_COUNT));
}

TEST(Medium_QueueReductions, SY_IN_MODE(ReadLocalMemoryInACommandGroup))
{
    sycl::queue queue;
    int sum = 0;
    queue
        .submit(
            [&sum](sycl::handler& handler)
            {
                const sycl::local_accessor<int, 1> local(sycl::range<1>(8), handler);
                handler.parallel_for(sycl::nd_range<1>(800, 8),
                                     sycl::reduction(&sum, 0, sycl::plus<int>()),
                                     [local](sycl::nd_item<1> item, auto& total)
                                     {
                                         const std::size_t own = item.get_local_id(0);
                                         local[own] = static_cast<int>(own);
                                         sycl::group_barrier(item.get_group());
                                         total += local[7 - own];
                                     });
            })
        .wait();
    EXPECT_EQ(sum, 2800);
}

TEST(Medium_QueueReductions, SY_IN_MODE(StartFromTheIdentityOverAnEmptyRange))
{
    sycl::queue queue;
    int over_range = 3;
    int over_groups = 4;
    int kept = 5;
    const auto add = [](auto, auto& total)
    {
        total += 1;
    };
    queue
        .submit(
            [&over_range, add](sycl::handler& handler)
            {
                handler.parallel_for(
                    sycl::range<1>(0),
                    sycl::reduction(&over_range, 0, sycl::plus<int>(), initialize_to_identity()),
                    add);
            })
        .wait();
    queue
        .parallel_for(sycl::nd_range<1>(0, 8),
                      sycl::reduction(&over_groups, sycl::plus<>(), initialize_to_identity()), add)
        .wait();
    queue.parallel_for(sycl::range<3>(4, 0, 4), sycl::reduction(&kept, sycl::plus<>()), add).wait();
    EXPECT_EQ(over_range, 0);
    EXPECT_EQ(over_groups, 0);
    EXPECT_EQ(kept, 5);
}

TEST(Medium_QueueReductions, SY_IN_MODE(ShareTheMemoryOfTheirQueueWithoutMixing))
{
    sycl::queue queue;
    std::vector<std::uint64_t> sums(60, 0);
    std::vector<sycl::event> events;
    for (std::size_t round = 0; round < sums.size(); ++round)
    {
        // More groups each time, so the memory grows while earlier kernels may still use it.
        events.push_back(queue.parallel_for(sycl::nd_range<1>((round + 1) * 64, 2),
                                            sycl::reduction(&sums[round], sycl::plus<>()),
                                            [](sycl::nd_item<1> item, auto& total)
                                            {
                                                total += item.get_global_id(0);
                                            }));
    }
    sycl::event::wait(events);
    for (std::size_t round = 0; round < sums.size(); ++round)
    {
        const std::uint64_t count = (round + 1) * 64;
        ASSERT_EQ(sums[round], count * (count - 1) / 2) << "in round " << round;
    }
}

TEST(Medium_QueueReductions, SY_IN_MODE(GiveTheSameSumInEveryRun))
{
    sycl::queue queue{sycl::property::queue::in_order()};
    std::vector<float> sums(20, 0.0F);
    for (float& sum : sums)
    {
        queue.parallel_for(sycl::range<1>(50000), sycl::reduction(&sum, sycl::plus<>()),
                           [](sycl::id<1> index, auto& total)
                           {
                               total += 1.0F / static_cast<float>(index[0] + 1);
                           });
    }
    queue.wait();
    EXPECT_EQ(sums, std::vector<float>(sums.size(), sums[0]));
    EXPECT_NEAR(sums[0], 11.39700F, 0.001F);
}

TEST(Medium_QueueReductions, SY_IN_MODE(AreFoundByTheTypeOfTheKernelTheProgramGave))
{
    sycl::queue queue;
    std::uint64_t sum = 0;
    queue.parallel_for(sycl::range<1>(10), sycl::reduction(&sum, sycl::plus<>()), AddsIndices{})
        .wait();
    EXPECT_EQ(sum, 45U);
    EXPECT_NO_THROW(static_cast<void>(sycl::get_kernel_id<AddsIndices>()));
    EXPECT_NO_THROW(static_cast<void>(sycl::get_kernel_id<NamedQueueReduction>()));
}

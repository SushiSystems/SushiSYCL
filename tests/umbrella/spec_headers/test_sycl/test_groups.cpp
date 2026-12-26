/**************************************************************************/
/* test_groups.cpp                                                        */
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
 * @file test_groups.cpp
 * @brief Tests what the work-items of a group do together, on the device a program gets.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/sycl.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <map>
#include <numeric>

#include "language_mode.hpp"

namespace
{
    /// @brief Holds what a work-item learns from its sub-group.
    struct SubGroupAnswers
    {
            std::size_t sub_group; /**< Is the number of the sub-group. */
            std::size_t total;     /**< Adds the numbers of the work-items in it. */
            bool has_last;         /**< Says that the last work-item of the group is in it. */
            bool are_others;       /**< Says that every work-item in it is another one. */
    };
} // namespace

TEST(Medium_SyclGroups, SY_IN_MODE(AsksASubGroupThatIsNotFull))
{
    constexpr std::size_t K_COUNT = 70;
    constexpr std::size_t K_LAST = K_COUNT - 1;
    sycl::queue queue;
    auto* const answers = sycl::malloc_shared<SubGroupAnswers>(K_COUNT, queue);
    queue
        .parallel_for(sycl::nd_range<1>(K_COUNT, K_COUNT),
                      [=](sycl::nd_item<1> item)
                      {
                          const sycl::sub_group lanes = item.get_sub_group();
                          const std::size_t own = item.get_local_id(0);
                          sycl::group_barrier(lanes);
                          answers[own] = {lanes.get_group_linear_id(),
                                          sycl::reduce_over_group(lanes, own, sycl::plus<>()),
                                          sycl::any_of_group(lanes, own == K_LAST),
                                          sycl::all_of_group(lanes, own != K_LAST)};
                      })
        .wait_and_throw();

    std::map<std::size_t, std::size_t> totals;
    for (std::size_t item = 0; item < K_COUNT; ++item)
    {
        totals[answers[item].sub_group] += item;
    }
    for (std::size_t item = 0; item < K_COUNT; ++item)
    {
        const bool is_with_last = answers[item].sub_group == answers[K_LAST].sub_group;
        EXPECT_EQ(answers[item].total, totals[answers[item].sub_group]);
        EXPECT_EQ(answers[item].has_last, is_with_last);
        EXPECT_EQ(answers[item].are_others, !is_with_last);
    }
    sycl::free(answers, queue);
}

TEST(Medium_SyclGroups, SY_IN_MODE(FillsAllTheLocalMemoryTheDeviceTells))
{
    constexpr std::size_t K_ITEMS = 64;
    sycl::queue queue;
    const std::size_t count =
        queue.get_device().get_info<sycl::info::device::local_mem_size>() / sizeof(unsigned int);
    std::size_t* const found = sycl::malloc_shared<std::size_t>(K_ITEMS, queue);
    queue
        .submit(
            [&](sycl::handler& group)
            {
                const sycl::local_accessor<unsigned int> numbers(count, group);
                group.parallel_for(
                    sycl::nd_range<1>(K_ITEMS, K_ITEMS),
                    [=](sycl::nd_item<1> item)
                    {
                        const std::size_t own = item.get_local_id(0);
                        for (std::size_t at = own; at < count; at += K_ITEMS)
                        {
                            numbers[at] = static_cast<unsigned int>(at);
                        }
                        sycl::group_barrier(item.get_group());
                        std::size_t right = 0;
                        for (std::size_t at = K_ITEMS - 1 - own; at < count; at += K_ITEMS)
                        {
                            right += numbers[at] == at ? 1 : 0;
                        }
                        found[own] = right;
                    });
            })
        .wait_and_throw();
    EXPECT_EQ(std::accumulate(found, found + K_ITEMS, std::size_t{0}), count);
    sycl::free(found, queue);
}

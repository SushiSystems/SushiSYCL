/**************************************************************************/
/* test_barrier_functions.cpp                                             */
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
 * @file test_barrier_functions.cpp
 * @brief Tests that the barriers without an event hold back what follows.
 * @author Mustafa Garip
 * @see tests/extension/enqueue_functions/README.md
 */

#include <SushiSYCL/enqueue_functions/barrier_functions.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace experimental = sycl::ext::oneapi::experimental;

namespace
{
    /// @brief Returns what a host task sees of a slow one before it when @p hold stands between.
    template <typename Hold>
    int seen_behind(const Hold& hold)
    {
        sycl::queue queue;
        std::atomic<int> number = 0;
        std::atomic<int> seen = -1;
        const sycl::event slow = queue.submit(
            [&number](sycl::handler& group)
            {
                group.host_task(
                    [&number]
                    {
                        std::this_thread::sleep_for(std::chrono::milliseconds(20));
                        number = 7;
                    });
            });
        hold(queue, slow);
        queue.submit(
            [&](sycl::handler& group)
            {
                group.host_task(
                    [&]
                    {
                        seen = number.load();
                    });
            });
        queue.wait();
        return seen;
    }
} // namespace

TEST(Medium_BarrierFunctions, HoldEverythingBefore)
{
    EXPECT_EQ(seen_behind(
                  [](sycl::queue& queue, const sycl::event&)
                  {
                      experimental::barrier(queue);
                  }),
              7);
    EXPECT_EQ(seen_behind(
                  [](sycl::queue& queue, const sycl::event&)
                  {
                      queue.submit(
                          [](sycl::handler& group)
                          {
                              experimental::barrier(group);
                          });
                  }),
              7);
}

TEST(Medium_BarrierFunctions, HoldTheEventsTheyAreGiven)
{
    EXPECT_EQ(seen_behind(
                  [](sycl::queue& queue, const sycl::event& slow)
                  {
                      experimental::partial_barrier(queue, {slow});
                  }),
              7);
    EXPECT_EQ(seen_behind(
                  [](sycl::queue& queue, const sycl::event& slow)
                  {
                      queue.submit(
                          [&slow](sycl::handler& group)
                          {
                              experimental::partial_barrier(group, {slow});
                          });
                  }),
              7);
}

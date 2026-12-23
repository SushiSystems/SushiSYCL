/**************************************************************************/
/* test_host_threads.cpp                                                  */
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
 * @file test_host_threads.cpp
 * @brief Tests threads that run tasks which may block.
 * @author Mustafa Garip
 * @see tests/runtime/host_tasks/README.md
 */

#include <SushiSYCL/host_tasks/host_threads.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <functional>
#include <latch>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Calls a function.
    class CallingTask final : public HostThreadTask
    {
        public:
            /// @brief Calls @p function.
            explicit CallingTask(std::function<void()> function) : function_(std::move(function))
            {
            }

            void run() noexcept override
            {
                function_();
            }

        private:
            std::function<void()> function_;
    };

    /// @brief Queues @p function on @p threads.
    void post(HostThreads& threads, std::function<void()> function)
    {
        ASSERT_EQ(threads.prepare(), Status::Ok);
        threads.post(std::make_shared<CallingTask>(std::move(function)));
    }
} // namespace

TEST(Medium_HostThreads, RunEachTaskOnceBeforeTheyEnd)
{
    std::atomic<int> runs = 0;
    {
        HostThreads threads(3);
        for (int task = 0; task < 200; ++task)
        {
            post(threads,
                 [&runs]
                 {
                     ++runs;
                 });
        }
    }
    EXPECT_EQ(runs, 200);
}

TEST(Medium_HostThreads, RunATaskThatAnotherOneWaitsFor)
{
    std::latch first(1);
    std::latch second(1);
    HostThreads threads(3);
    post(threads,
         [&first]
         {
             first.wait();
         });
    post(threads,
         [&second]
         {
             second.wait();
         });
    post(threads,
         [&first, &second]
         {
             first.count_down();
             second.count_down();
         });
}

TEST(Medium_HostThreads, RunTasksInTheirOrderOnOneThread)
{
    std::vector<int> order;
    std::vector<std::thread::id> threads_seen;
    {
        HostThreads threads(1);
        for (int task = 0; task < 50; ++task)
        {
            post(threads,
                 [&order, &threads_seen, task]
                 {
                     order.push_back(task);
                     threads_seen.push_back(std::this_thread::get_id());
                 });
        }
    }
    ASSERT_EQ(order.size(), 50U);
    for (int task = 0; task < 50; ++task)
    {
        EXPECT_EQ(order[static_cast<std::size_t>(task)], task);
        EXPECT_EQ(threads_seen[static_cast<std::size_t>(task)], threads_seen.front());
    }
    EXPECT_NE(threads_seen.front(), std::this_thread::get_id());
}

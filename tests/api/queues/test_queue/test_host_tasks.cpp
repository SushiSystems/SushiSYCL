/**************************************************************************/
/* test_host_tasks.cpp                                                    */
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
 * @file test_host_tasks.cpp
 * @brief Tests host tasks among the kernels and copies of a queue.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <exception>
#include <future>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "language_mode.hpp"

using sycl::handler;
using sycl::queue;

using Numbers = std::array<int, 1000>;

namespace
{
    /// @brief Gives @p task to @p made as a host task behind @p earlier.
    template <typename Task>
    sycl::event run_on_host(queue& made, Task task, const std::vector<sycl::event>& earlier = {})
    {
        return made.submit(
            [&](handler& group)
            {
                group.depends_on(earlier);
                group.host_task(std::move(task));
            });
    }

    /// @brief Returns a handler that adds the text of each exception to @p texts.
    sycl::async_handler list_in(std::vector<std::string>& texts)
    {
        return [&texts](sycl::exception_list failures)
        {
            for (const std::exception_ptr& failure : failures)
            {
                try
                {
                    std::rethrow_exception(failure);
                }
                catch (const std::exception& error)
                {
                    texts.emplace_back(error.what());
                }
            }
        };
    }

    /// @brief Does nothing.
    void leave_alone()
    {
    }
} // namespace

TEST(Medium_QueueHostTasks, SY_IN_MODE(RunBetweenTheKernelsOfAnInOrderQueue))
{
    queue made{sycl::property::queue::in_order{}};
    Numbers numbers{};
    int* const all = numbers.data();
    long long sum = 0;
    made.parallel_for(numbers.size(),
                      [=](sycl::id<1> index)
                      {
                          all[index] = static_cast<int>(index[0]);
                      });
    run_on_host(made,
                [&sum, &numbers]
                {
                    for (const int number : numbers)
                    {
                        sum += number;
                    }
                });
    made.parallel_for(numbers.size(),
                      [=](sycl::id<1> index)
                      {
                          all[index] += 1;
                      });
    made.wait_and_throw();
    EXPECT_EQ(sum, 999LL * 1000 / 2);
    EXPECT_EQ(numbers.back(), 1000);
}

TEST(Medium_QueueHostTasks, SY_IN_MODE(RunBehindTheEventsOfAnOutOfOrderQueue))
{
    queue made;
    int first = 0;
    int seen = 0;
    const sycl::event filled = made.fill(&first, 4, 1);
    const sycl::event read = run_on_host(made,
                                         [&]
                                         {
                                             seen = first;
                                         },
                                         {filled});
    int copied = 0;
    made.copy(&seen, &copied, 1, read).wait_and_throw();
    EXPECT_EQ(copied, 4);
    EXPECT_EQ(read.get_info<sycl::info::event::command_execution_status>(),
              sycl::info::event_command_status::complete);
}

TEST(Medium_QueueHostTasks, SY_IN_MODE(TakeATaskThatCanOnlyBeMovedAndAFunction))
{
    queue made;
    std::atomic<int> seen = 0;
    run_on_host(made,
                [&seen, number = std::make_unique<int>(9)]
                {
                    seen = *number;
                });
    made.submit(
        [&](handler& group)
        {
            group.host_task(leave_alone);
        });
    made.wait_and_throw();
    EXPECT_EQ(seen, 9);
}

TEST(Medium_QueueHostTasks, SY_IN_MODE(HandWhatTheyThrowToTheHandlerOnce))
{
    std::vector<std::string> texts;
    queue made{list_in(texts), sycl::property::queue::in_order{}};
    int number = 0;
    run_on_host(made,
                []
                {
                    throw std::runtime_error("no such file");
                });
    made.fill(&number, 1, 1);
    made.wait_and_throw();
    EXPECT_EQ(texts, std::vector<std::string>{"no such file"});
    EXPECT_EQ(number, 1);
    made.wait_and_throw();
    EXPECT_EQ(texts.size(), 1U);
}

TEST(Medium_QueueHostTasks, SY_IN_MODE(MayGiveCommandsButNotWaitForThemselves))
{
    std::vector<std::string> texts;
    queue made{list_in(texts)};
    int number = 0;
    int seen = 0;
    std::promise<sycl::event> behind;
    const sycl::event task = run_on_host(made,
                                         [&, own = behind.get_future()]() mutable
                                         {
                                             queue inner;
                                             inner.fill(&number, 6, 1).wait_and_throw();
                                             seen = number;
                                             own.get().wait();
                                             seen = 0;
                                         });
    behind.set_value(made.fill(&number, 7, 1, task));
    made.wait_and_throw();
    EXPECT_EQ(seen, 6);
    EXPECT_EQ(number, 7);
    ASSERT_EQ(texts.size(), 1U);
    EXPECT_NE(texts.front().find("SelfWait"), std::string::npos);
}

TEST(Medium_QueueHostTasks, SY_IN_MODE(KeepTheirQueueWhenTheyHoldTheLastShare))
{
    std::promise<void> gate;
    std::promise<int> seen;
    {
        queue made;
        run_on_host(made,
                    [&seen, made, opened = gate.get_future()]() mutable
                    {
                        opened.wait();
                        int number = 0;
                        queue inner = made;
                        inner.fill(&number, 8, 1).wait();
                        seen.set_value(number);
                    });
    }
    gate.set_value();
    EXPECT_EQ(seen.get_future().get(), 8);
}

TEST(Medium_QueueHostTasks, SY_IN_MODE(KeepTheOrderOfManyThreads))
{
    constexpr int K_ROUNDS = 100;
    const queue shared;
    std::array<int, 4> counts{};
    {
        std::vector<std::thread> threads;
        for (int& count : counts)
        {
            threads.emplace_back(
                [&count, made = shared]() mutable
                {
                    std::vector<sycl::event> last;
                    for (int round = 0; round < K_ROUNDS; ++round)
                    {
                        const sycl::event task = run_on_host(
                            made,
                            [&count]
                            {
                                ++count;
                            },
                            last);
                        last = {made.parallel_for(sycl::range<1>(1), task,
                                                  [to = &count](sycl::id<1>)
                                                  {
                                                      ++*to;
                                                  })};
                    }
                    last.front().wait();
                });
        }
        for (std::thread& thread : threads)
        {
            thread.join();
        }
    }
    EXPECT_EQ(counts, (std::array<int, 4>{200, 200, 200, 200}));
}

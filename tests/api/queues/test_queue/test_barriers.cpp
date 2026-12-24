/**************************************************************************/
/* test_barriers.cpp                                                      */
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
 * @file test_barriers.cpp
 * @brief Tests the barriers of queues and handlers on the host device.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include <SushiSYCL/queues/queue.hpp>

namespace
{
    /// @brief Holds a number that a slow host task sets and a later one reads.
    class SlowNumber final
    {
        public:
            /// @brief Gives @p queue a host task that sets the number after a while.
            sycl::event set_in(sycl::queue& queue)
            {
                return queue.submit(
                    [this](sycl::handler& group)
                    {
                        group.host_task(
                            [this]
                            {
                                std::this_thread::sleep_for(std::chrono::milliseconds(20));
                                number_ = 7;
                            });
                    });
            }

            /// @brief Gives @p queue a host task without dependencies that notes the number.
            void read_in(sycl::queue& queue)
            {
                queue.submit(
                    [this](sycl::handler& group)
                    {
                        group.host_task(
                            [this]
                            {
                                seen_ = number_.load();
                            });
                    });
            }

            /// @brief Returns the number the second task saw.
            int seen() const
            {
                return seen_;
            }

        private:
            std::atomic<int> number_ = 0;
            std::atomic<int> seen_ = -1;
    };
} // namespace

TEST(Medium_QueueBarriers, HoldWhatFollowsBehindEverythingBefore)
{
    sycl::queue queue;
    SlowNumber number;
    number.set_in(queue);
    queue.ext_oneapi_submit_barrier();
    number.read_in(queue);
    queue.wait();
    EXPECT_EQ(number.seen(), 7);
}

TEST(Medium_QueueBarriers, HoldWhatFollowsBehindTheEventsOfAnotherQueue)
{
    sycl::queue first;
    sycl::queue second;
    SlowNumber number;
    const sycl::event set = number.set_in(first);
    second.ext_oneapi_submit_barrier({set});
    number.read_in(second);
    second.wait();
    EXPECT_EQ(number.seen(), 7);
}

TEST(Medium_QueueBarriers, EndWithWhatTheyWaitFor)
{
    sycl::queue queue;
    SlowNumber number;
    const sycl::event set = number.set_in(queue);
    queue.ext_oneapi_submit_barrier().wait();
    EXPECT_EQ(set.get_info<sycl::info::event::command_execution_status>(),
              sycl::info::event_command_status::complete);
}

TEST(Medium_QueueBarriers, AreCommandsOfAHandlerToo)
{
    sycl::queue queue;
    SlowNumber number;
    const sycl::event set = number.set_in(queue);
    queue.submit(
        [&set](sycl::handler& group)
        {
            group.ext_oneapi_barrier({set});
        });
    queue.submit(
        [](sycl::handler& group)
        {
            group.ext_oneapi_barrier();
        });
    number.read_in(queue);
    queue.wait();
    EXPECT_EQ(number.seen(), 7);
}

TEST(Medium_QueueBarriers, HoldWhatFollowsBehindTheDependenciesOfTheirGroup)
{
    sycl::queue queue;
    SlowNumber number;
    const sycl::event set = number.set_in(queue);
    queue.submit(
        [&set](sycl::handler& group)
        {
            group.ext_oneapi_barrier(std::vector<sycl::event>{});
            group.depends_on(set);
        });
    number.read_in(queue);
    queue.wait();
    EXPECT_EQ(number.seen(), 7);
}

TEST(Medium_QueueBarriers, HoldNothingWithAnEmptyList)
{
    sycl::queue queue;
    queue.ext_oneapi_submit_barrier(std::vector<sycl::event>{}).wait();
    queue.submit(
        [](sycl::handler& group)
        {
            group.ext_oneapi_barrier(std::vector<sycl::event>{});
        });
    queue.wait();
    EXPECT_EQ(SYCL_EXT_ONEAPI_ENQUEUE_BARRIER, 1);
}

/**************************************************************************/
/* test_threads.cpp                                                       */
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
 * @file test_threads.cpp
 * @brief Tests queues that several threads use at the same time.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <mutex>
#include <thread>
#include <vector>

using sycl::queue;

namespace
{
    /// @brief Counts the commands each thread gives.
    inline constexpr int K_ROUNDS = 500;

    /// @brief Holds the memory one thread writes.
    using Row = std::array<int, 16>;

    /// @brief Holds the newest event of a thread, for the other one to wait for.
    class NewestEvent final
    {
        public:
            /// @brief Returns the event.
            sycl::event get()
            {
                const std::scoped_lock lock(mutex_);
                return event_;
            }

            /// @brief Replaces the event.
            void set(const sycl::event& event)
            {
                const std::scoped_lock lock(mutex_);
                event_ = event;
            }

        private:
            std::mutex mutex_;
            sycl::event event_;
    };

    /// @brief Counts @p row up in @p made, each command behind the one before it.
    void count_up(queue made, Row& row)
    {
        sycl::event last;
        for (int round = 1; round <= K_ROUNDS; ++round)
        {
            last = made.fill(row.data(), round, row.size(), last);
        }
        last.wait();
    }

    /// @brief Counts @p row up in @p made, each command behind the newest one of @p other.
    void count_up_behind(queue made, Row& row, NewestEvent& own, NewestEvent& other)
    {
        for (int round = 1; round <= K_ROUNDS; ++round)
        {
            own.set(made.fill(row.data(), round, row.size(), other.get()));
        }
        made.wait();
    }
} // namespace

TEST(Medium_QueueThreads, ShareOneQueue)
{
    const queue made;
    std::array<Row, 4> rows{};
    {
        std::vector<std::jthread> threads;
        for (Row& row : rows)
        {
            threads.emplace_back(
                [&made, &row]
                {
                    count_up(made, row);
                });
        }
    }
    for (const Row& row : rows)
    {
        EXPECT_EQ(row.front(), K_ROUNDS);
        EXPECT_EQ(row.back(), K_ROUNDS);
    }
}

TEST(Medium_QueueThreads, WaitForEachOthersQueuesWithoutADeadlock)
{
    const queue first{sycl::property::queue::in_order{}};
    const queue second{sycl::property::queue::in_order{}};
    NewestEvent of_first;
    NewestEvent of_second;
    Row left{};
    Row right{};
    {
        const std::jthread one(
            [&]
            {
                count_up_behind(first, left, of_first, of_second);
            });
        const std::jthread two(
            [&]
            {
                count_up_behind(second, right, of_second, of_first);
            });
    }
    EXPECT_EQ(left.back(), K_ROUNDS);
    EXPECT_EQ(right.back(), K_ROUNDS);
}

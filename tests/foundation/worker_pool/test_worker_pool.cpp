/**************************************************************************/
/* test_worker_pool.cpp                                                   */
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
 * @file test_worker_pool.cpp
 * @brief Tests that a pool runs every task and every chunk once and never waits for itself.
 * @author Mustafa Garip
 * @see tests/foundation/worker_pool/README.md
 */

#include <SushiSYCL/worker_pool/worker_pool.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <latch>
#include <map>
#include <set>
#include <thread>
#include <vector>

using SushiSYCL::WorkerPool;

namespace
{
    /// @brief Counts the chunks of the loops these tests run.
    constexpr std::uint64_t K_CHUNKS = 10000;

    /// @brief Returns how often each chunk of a loop of K_CHUNKS on @p worker ran.
    std::vector<int> runs_per_chunk(WorkerPool::Worker& worker)
    {
        std::vector<int> runs(K_CHUNKS, 0);
        worker.run_chunks(K_CHUNKS,
                          [&runs](std::uint64_t chunk, std::uint32_t)
                          {
                              ++runs[chunk];
                          });
        return runs;
    }

    /// @brief Returns whether every entry of @p runs is 1.
    bool each_ran_once(const std::vector<int>& runs)
    {
        return std::ranges::all_of(runs,
                                   [](int count)
                                   {
                                       return count == 1;
                                   });
    }
} // namespace

TEST(Medium_WorkerPool, RunsEveryTaskBeforeItEnds)
{
    std::atomic<int> runs{0};
    {
        WorkerPool pool(4);
        for (int task = 0; task < 1000; ++task)
        {
            pool.post(
                [&runs](WorkerPool::Worker&)
                {
                    ++runs;
                });
        }
    }
    EXPECT_EQ(runs, 1000);
}

TEST(Medium_WorkerPool, RunsEachChunkOnce)
{
    std::vector<int> runs;
    {
        WorkerPool pool(4);
        pool.post(
            [&runs](WorkerPool::Worker& worker)
            {
                runs = runs_per_chunk(worker);
            });
    }
    EXPECT_EQ(runs.size(), K_CHUNKS);
    EXPECT_TRUE(each_ran_once(runs));
}

TEST(Medium_WorkerPool, NumbersTheThreadThatRunsAChunk)
{
    constexpr std::uint32_t K_THREADS = 3;
    std::vector<std::thread::id> threads(K_CHUNKS);
    std::vector<std::uint32_t> thread_numbers(K_CHUNKS);
    {
        WorkerPool pool(K_THREADS);
        pool.post(
            [&](WorkerPool::Worker& worker)
            {
                worker.run_chunks(K_CHUNKS,
                                  [&](std::uint64_t chunk, std::uint32_t number)
                                  {
                                      threads[chunk] = std::this_thread::get_id();
                                      thread_numbers[chunk] = number;
                                  });
            });
    }
    std::map<std::thread::id, std::set<std::uint32_t>> numbers_of_thread;
    for (std::uint64_t chunk = 0; chunk < K_CHUNKS; ++chunk)
    {
        ASSERT_LT(thread_numbers[chunk], K_THREADS);
        numbers_of_thread[threads[chunk]].insert(thread_numbers[chunk]);
    }
    for (const auto& [thread, seen] : numbers_of_thread)
    {
        EXPECT_EQ(seen.size(), 1U);
    }
}

TEST(Medium_WorkerPool, RunsNothingForALoopWithoutChunks)
{
    int runs = 0;
    {
        WorkerPool pool(2);
        pool.post(
            [&runs](WorkerPool::Worker& worker)
            {
                worker.run_chunks(0,
                                  [&runs](std::uint64_t, std::uint32_t)
                                  {
                                      ++runs;
                                  });
            });
    }
    EXPECT_EQ(runs, 0);
}

TEST(Medium_WorkerPool, TaskOnTheOnlyThreadRunsItsOwnLoop)
{
    std::vector<int> runs;
    {
        WorkerPool pool(1);
        pool.post(
            [&](WorkerPool::Worker& worker)
            {
                runs = runs_per_chunk(worker);
            });
    }
    EXPECT_EQ(runs.size(), K_CHUNKS);
    EXPECT_TRUE(each_ran_once(runs));
}

TEST(Medium_WorkerPool, RunsTheLoopsOfSeveralTasksAtOnce)
{
    std::atomic<int> complete{0};
    {
        WorkerPool pool(3);
        for (int task = 0; task < 6; ++task)
        {
            pool.post(
                [&complete](WorkerPool::Worker& worker)
                {
                    complete += each_ran_once(runs_per_chunk(worker)) ? 1 : 0;
                });
        }
    }
    EXPECT_EQ(complete, 6);
}

TEST(Medium_WorkerPool, SaysThatATaskWaitsWhileItsThreadIsBusy)
{
    std::latch started(1);
    std::latch may_end(1);
    WorkerPool pool(1);
    pool.post(
        [&](WorkerPool::Worker&)
        {
            started.count_down();
            may_end.wait();
        });
    started.wait();
    EXPECT_FALSE(pool.has_waiting_task());
    pool.post(
        [](WorkerPool::Worker&)
        {
        });
    EXPECT_TRUE(pool.has_waiting_task());
    may_end.count_down();
}

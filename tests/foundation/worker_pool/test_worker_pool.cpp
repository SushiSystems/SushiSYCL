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
#include <thread>
#include <vector>

using SushiSYCL::WorkerPool;

namespace
{
    /// @brief Counts the chunks of the loops these tests run.
    constexpr std::uint64_t K_CHUNKS = 10000;

    /// @brief Returns how often @p pool ran each chunk of a loop of K_CHUNKS.
    std::vector<int> runs_per_chunk(WorkerPool& pool)
    {
        std::vector<int> runs(K_CHUNKS, 0);
        pool.run_chunks(K_CHUNKS,
                        [&runs](std::uint64_t chunk)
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
                [&runs]
                {
                    ++runs;
                });
        }
    }
    EXPECT_EQ(runs, 1000);
}

TEST(Medium_WorkerPool, RunsEachChunkOnce)
{
    WorkerPool pool(4);
    EXPECT_TRUE(each_ran_once(runs_per_chunk(pool)));
}

TEST(Medium_WorkerPool, RunsNothingForALoopWithoutChunks)
{
    WorkerPool pool(2);
    int runs = 0;
    pool.run_chunks(0,
                    [&runs](std::uint64_t)
                    {
                        ++runs;
                    });
    EXPECT_EQ(runs, 0);
}

TEST(Medium_WorkerPool, TaskOnTheOnlyThreadRunsItsOwnLoop)
{
    std::vector<int> runs;
    {
        WorkerPool pool(1);
        pool.post(
            [&]
            {
                runs = runs_per_chunk(pool);
            });
    }
    EXPECT_EQ(runs.size(), K_CHUNKS);
    EXPECT_TRUE(each_ran_once(runs));
}

TEST(Medium_WorkerPool, RunsLoopsOfSeveralThreadsAtOnce)
{
    WorkerPool pool(2);
    std::atomic<int> complete{0};
    {
        std::vector<std::jthread> callers;
        for (int caller = 0; caller < 4; ++caller)
        {
            callers.emplace_back(
                [&]
                {
                    complete += each_ran_once(runs_per_chunk(pool)) ? 1 : 0;
                });
        }
    }
    EXPECT_EQ(complete, 4);
}

TEST(Medium_WorkerPool, SaysThatATaskWaitsWhileItsThreadIsBusy)
{
    std::latch started(1);
    std::latch may_end(1);
    WorkerPool pool(1);
    pool.post(
        [&]
        {
            started.count_down();
            may_end.wait();
        });
    started.wait();
    EXPECT_FALSE(pool.has_waiting_task());
    pool.post(
        []
        {
        });
    EXPECT_TRUE(pool.has_waiting_task());
    may_end.count_down();
}

/**************************************************************************/
/* worker_pool.cpp                                                        */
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
 * @file worker_pool.cpp
 * @brief Defines the threads that run tasks and chunked loops.
 * @author Mustafa Garip
 * @see modules/foundation/worker_pool/README.md
 */

#include <SushiSYCL/worker_pool/worker_pool.hpp>

#include <algorithm>
#include <atomic>
#include <utility>

namespace SushiSYCL
{
    /// @brief Holds one loop on the stack of the thread that asked for it.
    struct WorkerPool::Loop
    {
            ChunkFunction run;                  /**< Runs one chunk. */
            void* context;                      /**< Goes to `run`. */
            std::uint64_t chunk_count;          /**< Counts the chunks. */
            std::atomic<std::uint64_t> next{0}; /**< Holds the first chunk nobody took. */
            std::uint32_t helpers =
                0; /**< Counts the pool's threads inside; the pool's lock guards it. */

            /// @brief Takes and runs chunks on the thread @p thread until none is left.
            void take_chunks(std::uint32_t thread) noexcept
            {
                for (std::uint64_t chunk = next.fetch_add(1, std::memory_order_relaxed);
                     chunk < chunk_count; chunk = next.fetch_add(1, std::memory_order_relaxed))
                {
                    run(context, chunk, thread);
                }
            }
    };

    WorkerPool::WorkerPool(std::uint32_t thread_count)
    {
        threads_.reserve(thread_count);
        loops_.reserve(thread_count);
        try
        {
            for (std::uint32_t index = 0; index < thread_count; ++index)
            {
                threads_.emplace_back(
                    [this, index]
                    {
                        work(index);
                    });
            }
        }
        catch (...)
        {
            stop();
            throw;
        }
    }

    WorkerPool::~WorkerPool()
    {
        stop();
    }

    std::uint32_t WorkerPool::thread_count() const noexcept
    {
        return static_cast<std::uint32_t>(threads_.size());
    }

    void WorkerPool::post(std::function<void(Worker&)> task)
    {
        {
            const std::scoped_lock lock(mutex_);
            tasks_.push_back(std::move(task));
        }
        work_ready_.notify_one();
    }

    bool WorkerPool::has_waiting_task() const
    {
        const std::scoped_lock lock(mutex_);
        return !tasks_.empty();
    }

    void WorkerPool::run_loop(std::uint32_t thread, std::uint64_t chunk_count, ChunkFunction run,
                              void* context)
    {
        Loop loop{.run = run, .context = context, .chunk_count = chunk_count};
        if (chunk_count < 2)
        {
            loop.take_chunks(thread);
            return;
        }
        {
            const std::scoped_lock lock(mutex_);
            loops_.push_back(&loop);
        }
        work_ready_.notify_all();
        loop.take_chunks(thread);

        std::unique_lock lock(mutex_);
        std::erase(loops_, &loop);
        // Every chunk is taken; a helper may still be inside its last one.
        loop_left_.wait(lock,
                        [&loop]
                        {
                            return loop.helpers == 0;
                        });
    }

    void WorkerPool::work(std::uint32_t thread) noexcept
    {
        Worker worker(*this, thread);
        std::unique_lock lock(mutex_);
        while (true)
        {
            work_ready_.wait(lock,
                             [this]
                             {
                                 return is_stopping_ || !loops_.empty() || !tasks_.empty();
                             });
            if (!tasks_.empty())
            {
                std::function<void(Worker&)> task = std::move(tasks_.front());
                tasks_.pop_front();
                lock.unlock();
                task(worker);
                task = nullptr;
                lock.lock();
            }
            else if (!loops_.empty())
            {
                Loop& loop = *loops_.front();
                ++loop.helpers;
                lock.unlock();
                loop.take_chunks(thread);
                lock.lock();
                // The loop has no chunk left, so no other thread looks at it again.
                std::erase(loops_, &loop);
                if (--loop.helpers == 0)
                {
                    loop_left_.notify_all();
                }
            }
            else
            {
                return;
            }
        }
    }

    void WorkerPool::stop() noexcept
    {
        {
            const std::scoped_lock lock(mutex_);
            is_stopping_ = true;
        }
        work_ready_.notify_all();
        for (std::thread& thread : threads_)
        {
            thread.join();
        }
    }
} // namespace SushiSYCL

/**************************************************************************/
/* worker_pool.hpp                                                        */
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
 * @file worker_pool.hpp
 * @brief Declares a fixed set of threads that run tasks and chunked loops.
 * @author Mustafa Garip
 * @see modules/foundation/worker_pool/README.md
 */

#pragma once

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <type_traits>
#include <vector>

namespace SushiSYCL
{
    /**
     * @brief Runs tasks and the chunks of loops on threads it keeps for its whole life.
     *
     * Any thread may call it. A task and a chunk throw nothing; an exception ends the program.
     */
    class WorkerPool final
    {
        public:
            /// @brief Is a thread of the pool while it runs a task.
            class Worker final
            {
                public:
                    Worker(const Worker&) = delete;
                    Worker& operator=(const Worker&) = delete;
                    Worker(Worker&&) = delete;
                    Worker& operator=(Worker&&) = delete;
                    ~Worker() = default;

                    /// @brief Returns how many threads the pool has.
                    [[nodiscard]] std::uint32_t thread_count() const noexcept
                    {
                        return pool_.thread_count();
                    }

                    /**
                     * @brief Calls @p run once per chunk below @p chunk_count; returns after the last.
                     *
                     * @p run receives the chunk and the number of the thread that runs it, from 0 on.
                     * This thread takes chunks too, so a loop cannot block the pool. Threads without a
                     * task join it, and the chunks run in no particular order.
                     */
                    template <typename Run>
                    void run_chunks(std::uint64_t chunk_count, Run&& run)
                    {
                        using Callable = std::remove_reference_t<Run>;
                        pool_.run_loop(
                            index_, chunk_count,
                            [](void* context, std::uint64_t chunk, std::uint32_t thread) noexcept
                            {
                                (*static_cast<Callable*>(context))(chunk, thread);
                            },
                            const_cast<void*>(static_cast<const void*>(std::addressof(run))));
                    }

                private:
                    friend class WorkerPool;

                    /// @brief Is the thread @p index of @p pool.
                    Worker(WorkerPool& pool, std::uint32_t index) noexcept
                        : pool_(pool), index_(index)
                    {
                    }

                    WorkerPool& pool_;
                    std::uint32_t index_;
            };

            /**
             * @brief Starts @p thread_count threads.
             *
             * @pre @p thread_count is at least 1.
             * @throws std::system_error The system starts no more threads.
             */
            explicit WorkerPool(std::uint32_t thread_count);

            WorkerPool(const WorkerPool&) = delete;
            WorkerPool& operator=(const WorkerPool&) = delete;
            WorkerPool(WorkerPool&&) = delete;
            WorkerPool& operator=(WorkerPool&&) = delete;

            /// @brief Runs the tasks still waiting, then ends the threads.
            ~WorkerPool();

            /// @brief Returns how many threads there are.
            [[nodiscard]] std::uint32_t thread_count() const noexcept;

            /// @brief Queues @p task behind the tasks already waiting.
            /// @throws std::bad_alloc There is no memory for the task, which is then not queued.
            void post(std::function<void(Worker&)> task);

            /// @brief Returns whether a task waits for a thread.
            [[nodiscard]] bool has_waiting_task() const;

        private:
            /// @brief Runs one chunk of the callable @p context points to on the thread @p thread.
            using ChunkFunction = void (*)(void* context, std::uint64_t chunk,
                                           std::uint32_t thread) noexcept;

            struct Loop;

            /// @brief Shares the chunks of one loop between the calling thread @p thread and the idle
            /// ones.
            void run_loop(std::uint32_t thread, std::uint64_t chunk_count, ChunkFunction run,
                          void* context);

            /// @brief Serves loops and tasks on the thread @p thread until the pool ends.
            void work(std::uint32_t thread) noexcept;

            /// @brief Ends the threads that were started.
            void stop() noexcept;

            mutable std::mutex mutex_;
            std::condition_variable work_ready_;
            std::condition_variable loop_left_;
            std::deque<std::function<void(Worker&)>> tasks_;
            std::vector<Loop*> loops_;
            std::vector<std::thread> threads_;
            bool is_stopping_ = false;
    };
} // namespace SushiSYCL

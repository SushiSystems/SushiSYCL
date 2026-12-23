/**************************************************************************/
/* host_threads.hpp                                                       */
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
 * @file host_threads.hpp
 * @brief Declares the threads that run host tasks.
 * @author Mustafa Garip
 * @see modules/runtime/host_tasks/README.md
 */

#pragma once

#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Is run once by a thread of `HostThreads`.
    class HostThreadTask
    {
        public:
            HostThreadTask() = default;
            HostThreadTask(const HostThreadTask&) = delete;
            HostThreadTask& operator=(const HostThreadTask&) = delete;
            HostThreadTask(HostThreadTask&&) = delete;
            HostThreadTask& operator=(HostThreadTask&&) = delete;
            virtual ~HostThreadTask() = default;

            /// @brief Does the work of the task; it may block.
            virtual void run() noexcept = 0;

        private:
            friend class HostThreads;

            std::shared_ptr<HostThreadTask> next_;
    };

    /**
     * @brief Runs tasks that may block, on as many threads as they need up to a limit.
     *
     * A task that finds no idle thread gets a new one, so a task that waits for another cannot keep
     * it from running before the limit is reached. The threads stay. Any thread may call it.
     */
    class HostThreads final
    {
        public:
            /// @brief Starts no thread yet, and never more than @p most, which is at least 1.
            explicit HostThreads(std::uint32_t most) noexcept;

            HostThreads(const HostThreads&) = delete;
            HostThreads& operator=(const HostThreads&) = delete;
            HostThreads(HostThreads&&) = delete;
            HostThreads& operator=(HostThreads&&) = delete;

            /// @brief Runs the tasks still waiting, then ends the threads.
            ~HostThreads();

            /// @brief Starts the first thread, unless there is one.
            /// @return `Status::OutOfHostMemory` when the system starts none.
            Status prepare() noexcept;

            /// @brief Queues @p task behind the tasks already waiting.
            /// @pre `prepare` has succeeded.
            void post(std::shared_ptr<HostThreadTask> task) noexcept;

        private:
            /// @brief Starts a thread and returns whether the system had one.
            /// @pre The lock is held.
            bool start_thread() noexcept;

            /// @brief Runs tasks until the object ends.
            void work() noexcept;

            const std::uint32_t most_;
            std::mutex mutex_;
            std::condition_variable work_ready_;
            std::shared_ptr<HostThreadTask> first_;
            HostThreadTask* last_ = nullptr;
            std::uint64_t waiting_ = 0;
            std::uint64_t idle_ = 0;
            bool is_stopping_ = false;
            std::vector<std::thread> threads_;
    };
} // namespace SushiSYCL::Runtime

/**************************************************************************/
/* mutex_keeper.hpp                                                       */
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
 * @file mutex_keeper.hpp
 * @brief Declares the thread that holds a mutex of the program.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

#include <SushiSYCL/buffer_requests/host_mutex_callbacks.hpp>

namespace SushiSYCL::Api
{
    class GuardedData;

    /**
     * @brief Keeps a mutex of the program locked while somebody uses the data it guards.
     *
     * A thread of the keeper locks and unlocks it, since C++ wants both from one thread. Before it
     * unlocks, every user has ended and the program has the data. A use is a shared lock of the
     * keeper; `MutexUse` holds one. Any thread may call it, but none that holds the lock of a buffer.
     */
    class MutexKeeper final
    {
        public:
            /// @brief Starts the thread, which leaves @p mutex alone until the first use.
            explicit MutexKeeper(const HostMutexCallbacks& mutex);

            MutexKeeper(const MutexKeeper&) = delete;
            MutexKeeper& operator=(const MutexKeeper&) = delete;
            MutexKeeper(MutexKeeper&&) = delete;
            MutexKeeper& operator=(MutexKeeper&&) = delete;

            /// @brief Waits until the mutex is unlocked and ends the thread.
            /// @pre No use lasts.
            ~MutexKeeper();

            /// @brief Guards @p data from now on, until it is removed.
            void add(GuardedData& data);

            /// @brief Guards @p data no longer, and touches it no more after the return.
            void remove(GuardedData& data);

            /// @brief Begins a use and waits until the mutex is locked.
            /// @pre The calling thread does not hold the mutex.
            void lock_shared();

            /// @brief Ends a use; the mutex stays locked until the commands given in it have ended.
            void unlock_shared();

        private:
            /// @brief Locks the mutex for each stretch of uses until the object ends.
            void work() noexcept;

            /// @brief Blocks until no use lasts and everyone who uses the data has ended.
            /// @param state Holds the lock of the object, and lets go of it to wait.
            void wait_until_unused(std::unique_lock<std::mutex>& state);

            const HostMutexCallbacks mutex_;
            std::mutex state_;
            std::condition_variable changed_;
            std::vector<GuardedData*> guarded_;
            std::uint64_t open_uses_ = 0;
            std::uint64_t begun_uses_ = 0;
            bool is_locked_ = false;
            bool is_stopping_ = false;
            // It uses the other members, so it starts last.
            std::thread thread_;
    };
} // namespace SushiSYCL::Api

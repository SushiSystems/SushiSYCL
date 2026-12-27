/**************************************************************************/
/* program_mutex.hpp                                                      */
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
 * @file program_mutex.hpp
 * @brief Holds a mutex as a program would.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#pragma once

#include <mutex>

#include <SushiSYCL/buffer_requests/host_mutex_callbacks.hpp>

/// @brief Is a mutex of the program, which a test locks like any other one.
class ProgramMutex final
{
    public:
        /// @brief Locks it for the test.
        void lock()
        {
            mutex_.lock();
        }

        /// @brief Unlocks it for the test.
        void unlock()
        {
            mutex_.unlock();
        }

        /// @brief Returns whether another thread holds it.
        [[nodiscard]] bool is_taken()
        {
            const std::unique_lock attempt(mutex_, std::try_to_lock);
            return !attempt.owns_lock();
        }

        /// @brief Returns the callbacks the library locks it with.
        [[nodiscard]] SushiSYCL::Api::HostMutexCallbacks callbacks() noexcept
        {
            return {&mutex_,
                    [](void* mutex) noexcept
                    {
                        static_cast<std::mutex*>(mutex)->lock();
                    },
                    [](void* mutex) noexcept
                    {
                        static_cast<std::mutex*>(mutex)->unlock();
                    }};
        }

    private:
        std::mutex mutex_;
};

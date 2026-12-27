/**************************************************************************/
/* test_host_mutex.cpp                                                    */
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
 * @file test_host_mutex.cpp
 * @brief Tests that the callbacks lock the mutex of the program.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/host_mutex.hpp>

#include <gtest/gtest.h>

#include <mutex>
#include <thread>

using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns whether another thread than the calling one can lock @p mutex.
    bool is_free(std::mutex& mutex)
    {
        bool was_free = false;
        std::thread(
            [&]
            {
                const std::unique_lock attempt(mutex, std::try_to_lock);
                was_free = attempt.owns_lock();
            })
            .join();
        return was_free;
    }
} // namespace

TEST(Medium_HostMutex, IsLockedAndUnlockedByItsCallbacks)
{
    std::mutex mutex;
    const HostMutexCallbacks callbacks = host_mutex_callbacks(mutex);
    callbacks.lock(callbacks.mutex);
    EXPECT_FALSE(is_free(mutex));
    callbacks.unlock(callbacks.mutex);
    EXPECT_TRUE(is_free(mutex));
}

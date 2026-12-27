/**************************************************************************/
/* test_mutex_keeper.cpp                                                  */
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
 * @file test_mutex_keeper.cpp
 * @brief Tests when a mutex of the program is locked, and what happens before it is unlocked.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/mutex_keeper.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <thread>

#include <SushiSYCL/shared_buffer/access_user.hpp>
#include <SushiSYCL/shared_buffer/earlier_users.hpp>
#include <SushiSYCL/shared_buffer/guarded_data.hpp>
#include <SushiSYCL/submission/host_point.hpp>

#include "program_mutex.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::HostPoint;
using namespace SushiSYCL::Api;

/// @brief Counts how often the program gets it, and notes whether its user had ended by then.
class CountedData final : public GuardedData
{
    public:
        void list_users(EarlierUsers& users) override
        {
            if (user)
            {
                users.add(*user);
            }
        }

        void hand_over() override
        {
            came_after_its_user = has_user_ended.load();
            ++count;
        }

        std::optional<AccessUser> user;
        std::atomic<bool> has_user_ended = false;
        std::atomic<bool> came_after_its_user = false;
        std::atomic<int> count = 0;
};

/// @brief Has a mutex, its keeper and two pieces of data behind it.
class Medium_MutexKeeper : public testing::Test
{
    protected:
        void SetUp() override
        {
            keeper.add(first);
            keeper.add(second);
        }

        CountedData first;
        CountedData second;
        ProgramMutex mutex;
        MutexKeeper keeper{mutex.callbacks()};
};

TEST_F(Medium_MutexKeeper, KeepsTheMutexUntilTheLastUseEnds)
{
    std::shared_lock one(keeper);
    std::shared_lock other(keeper);
    EXPECT_TRUE(mutex.is_taken());
    one.unlock();
    EXPECT_TRUE(mutex.is_taken());
    EXPECT_EQ(first.count, 0);
    other.unlock();
    const std::scoped_lock program(mutex);
    EXPECT_EQ(first.count, 1);
}

TEST_F(Medium_MutexKeeper, HandsTheDataOverAfterItsUsers)
{
    HostPoint end = HostPoint::create({}).value();
    first.user.emplace(end.mark(), end.mark());
    std::shared_lock(keeper).unlock();
    EXPECT_TRUE(mutex.is_taken());
    first.has_user_ended = true;
    end.reach(Status::Ok);
    const std::scoped_lock program(mutex);
    EXPECT_TRUE(first.came_after_its_user);
}

TEST_F(Medium_MutexKeeper, HandsOverAllItGuards)
{
    std::shared_lock(keeper).unlock();
    const std::scoped_lock program(mutex);
    EXPECT_EQ(first.count, 1);
    EXPECT_EQ(second.count, 1);
}

TEST_F(Medium_MutexKeeper, LeavesRemovedDataAlone)
{
    keeper.remove(second);
    std::shared_lock(keeper).unlock();
    const std::scoped_lock program(mutex);
    EXPECT_EQ(first.count, 1);
    EXPECT_EQ(second.count, 0);
}

TEST_F(Medium_MutexKeeper, GivesNoUseWhileTheProgramHoldsTheMutex)
{
    std::atomic<bool> is_given = false;
    std::unique_lock program(mutex);
    std::jthread user(
        [&]
        {
            const std::shared_lock use(keeper);
            is_given = true;
        });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_FALSE(is_given);
    program.unlock();
    user.join();
    EXPECT_TRUE(is_given);
}

TEST_F(Medium_MutexKeeper, LeavesTheMutexAloneWithoutAUse)
{
    const std::scoped_lock program(mutex);
    const MutexKeeper idle(mutex.callbacks());
    EXPECT_EQ(first.count, 0);
}

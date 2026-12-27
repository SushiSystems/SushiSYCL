/**************************************************************************/
/* test_mutex_keepers.cpp                                                 */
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
 * @file test_mutex_keepers.cpp
 * @brief Tests that buffers with one mutex find one keeper.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/mutex_keepers.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <mutex>
#include <shared_mutex>

#include <SushiSYCL/shared_buffer/mutex_keeper.hpp>

#include "program_mutex.hpp"

using namespace SushiSYCL::Api;

TEST(Medium_MutexKeepers, HaveOneKeeperPerMutex)
{
    ProgramMutex mutex;
    ProgramMutex other;
    MutexKeepers keepers;
    const std::shared_ptr<MutexKeeper> keeper = keepers.keeper_of(mutex.callbacks());
    ASSERT_NE(keeper, nullptr);
    EXPECT_EQ(keepers.keeper_of(mutex.callbacks()), keeper);
    EXPECT_NE(keepers.keeper_of(other.callbacks()), keeper);
}

TEST(Medium_MutexKeepers, HaveNoKeeperWithoutAMutex)
{
    EXPECT_EQ(MutexKeepers().keeper_of({}), nullptr);
}

TEST(Medium_MutexKeepers, LetAKeeperGoWithItsLastHolder)
{
    ProgramMutex mutex;
    MutexKeepers keepers;
    const std::weak_ptr<MutexKeeper> gone = keepers.keeper_of(mutex.callbacks());
    EXPECT_TRUE(gone.expired());
    const std::shared_ptr<MutexKeeper> next = keepers.keeper_of(mutex.callbacks());
    const std::shared_lock use(*next);
    EXPECT_TRUE(mutex.is_taken());
}

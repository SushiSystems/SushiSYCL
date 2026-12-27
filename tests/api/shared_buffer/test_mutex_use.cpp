/**************************************************************************/
/* test_mutex_use.cpp                                                     */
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
 * @file test_mutex_use.cpp
 * @brief Tests how long a use keeps a mutex locked.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/mutex_use.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <mutex>
#include <optional>
#include <utility>

#include "program_mutex.hpp"

using namespace SushiSYCL::Api;

TEST(Medium_MutexUse, NeedsNoMutex)
{
    EXPECT_FALSE(MutexUse(nullptr).has_mutex());
}

TEST(Medium_MutexUse, KeepsTheMutexAndItsKeeperWhereverItMoves)
{
    ProgramMutex mutex;
    auto keeper = std::make_shared<MutexKeeper>(mutex.callbacks());
    const std::weak_ptr<MutexKeeper> watched = keeper;
    std::optional<MutexUse> use(std::in_place, std::move(keeper));
    EXPECT_TRUE(use->has_mutex());
    {
        const MutexUse moved = std::move(*use);
        use.reset();
        EXPECT_TRUE(mutex.is_taken());
        EXPECT_FALSE(watched.expired());
    }
    EXPECT_TRUE(watched.expired());
    const std::scoped_lock program(mutex);
}

/**************************************************************************/
/* test_retired_objects.cpp                                               */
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
 * @file test_retired_objects.cpp
 * @brief Tests that a queue nobody holds ends after its commands.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/retired_objects.hpp>

#include <gtest/gtest.h>

#include "recorded_shared_queue.hpp"

using SushiSYCL::Api::QueueOrder;

TEST(Small_RetiredObjects, KeepAQueueUntilItsCommandsHaveEnded)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    static_cast<void>(queue.copy_behind());
    queue.let_go();
    EXPECT_EQ(queue.ends(), 0);
    EXPECT_EQ(queue.recording().waits, 0);
    queue.retired().collect();
    EXPECT_EQ(queue.ends(), 0);
    queue.recording().is_reached = true;
    queue.retired().collect();
    EXPECT_EQ(queue.ends(), 1);
}

TEST(Small_RetiredObjects, EndAQueueWithoutCommandsAtOnce)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    queue.let_go();
    EXPECT_EQ(queue.ends(), 1);
}

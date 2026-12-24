/**************************************************************************/
/* test_kept_queue.cpp                                                    */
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
 * @file test_kept_queue.cpp
 * @brief Tests how long a share keeps a queue.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/kept_queue.hpp>

#include <gtest/gtest.h>

#include "recorded_shared_queue.hpp"

using namespace SushiSYCL::Api;

TEST(Small_KeptQueue, OutlivesTheOtherShares)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    {
        const KeptQueue kept = keep(*queue);
        const KeptQueue copy = kept;
        queue.let_go();
        EXPECT_EQ(queue.ends(), 0);
    }
    EXPECT_EQ(queue.ends(), 1);
}

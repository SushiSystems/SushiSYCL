/**************************************************************************/
/* test_queue_commands.cpp                                                */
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
 * @file test_queue_commands.cpp
 * @brief Tests which event names a command, also one without work.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue_commands.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/queues/queue.hpp>

TEST(Medium_QueueCommands, GiveAnEventToACommandWithoutWork)
{
    sycl::queue queue;
    int number = 1;
    sycl::event filled = queue.fill(&number, 2, 0);
    sycl::event copied = queue.memcpy(&number, nullptr, 0, filled);
    EXPECT_NE(filled, copied);
    copied.wait();
    EXPECT_EQ(number, 1);
}

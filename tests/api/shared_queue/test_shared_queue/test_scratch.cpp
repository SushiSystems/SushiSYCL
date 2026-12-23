/**************************************************************************/
/* test_scratch.cpp                                                       */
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
 * @file test_scratch.cpp
 * @brief Tests which kernels of a shared queue share memory.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include <gtest/gtest.h>

#include <set>

#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Issues a command that borrows memory and returns where the memory is.
    void* bytes_lent_by(RecordedSharedQueue& queue)
    {
        void* bytes = nullptr;
        EventTicket ticket;
        EXPECT_EQ(queue->issue_through(
                      [&bytes](SushiSYCL::Runtime::InOrderQueue& lane,
                               SushiSYCL::Runtime::QueueScratch& scratch)
                      {
                          bytes = scratch.reserve(1, 64).value().bytes;
                          return lane.issue(K_SHARED_COPY);
                      },
                      {}, ticket),
                  Status::Ok);
        return bytes;
    }
} // namespace

TEST(Small_SharedQueueScratch, IsOneMemoryForKernelsThatFollowEachOther)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    EXPECT_EQ(bytes_lent_by(queue), bytes_lent_by(queue));
}

TEST(Small_SharedQueueScratch, IsAnotherMemoryForKernelsThatMayOverlap)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    std::set<void*> places;
    while (places.size() < SharedQueue::K_LANES)
    {
        ASSERT_TRUE(places.insert(bytes_lent_by(queue)).second);
    }
    EXPECT_TRUE(places.contains(bytes_lent_by(queue)));
}

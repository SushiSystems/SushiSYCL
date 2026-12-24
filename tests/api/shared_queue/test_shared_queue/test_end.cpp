/**************************************************************************/
/* test_end.cpp                                                           */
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
 * @file test_end.cpp
 * @brief Tests what the last share of a queue leaves behind.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include <gtest/gtest.h>

#include <SushiLog/log/log_capture.hpp>

#include "recorded_shared_queue.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Small_SharedQueueEnd, ComesWithTheLastShare)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    SharedQueue& shared = *queue;
    shared.retain();
    queue.let_go();
    EXPECT_EQ(queue.ends(), 0);
    shared.release();
    EXPECT_EQ(queue.ends(), 1);
}

TEST(Small_SharedQueueEnd, LogsAFailureNobodyAskedFor)
{
    const SushiLog::LogCapture capture;
    RecordedSharedQueue queue(QueueOrder::InOrder);
    static_cast<void>(queue.copy_behind());
    queue.recording().is_reached = true;
    queue.recording().end = Status::BackendFailure;
    queue.let_go();
    EXPECT_EQ(queue.ends(), 1);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST(Small_SharedQueueEnd, LeavesTheCallbacksToACallerWhoGetsNoQueue)
{
    SushiSYCL::RecordingBackend::RecordingContext context;
    context.recording().stream_creation = Status::OutOfDeviceMemory;
    SushiSYCL::Runtime::UsmHeap heap(context);
    RetiredObjects retired;
    int ends = 0;
    const QueueCallbacks callbacks{&ends,
                                   [](void* data)
                                   {
                                       ++*static_cast<int*>(data);
                                   },
                                   nullptr};
    EXPECT_EQ(SharedQueue::create({&context, &heap, 1, 0, {}, {}}, {QueueOrder::InOrder}, callbacks,
                                  retired)
                  .status(),
              Status::OutOfDeviceMemory);
    EXPECT_EQ(ends, 0);
}

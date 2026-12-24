/**************************************************************************/
/* test_shared_graph.cpp                                                  */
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
 * @file test_shared_graph.cpp
 * @brief Tests which queues give a graph their commands, and when they stop.
 * @author Mustafa Garip
 * @see tests/api/shared_graphs/README.md
 */

#include <SushiSYCL/shared_graphs/shared_graph.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/graph/graph_stream.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

#include "recorded_device.hpp"

using namespace SushiSYCL;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns a graph for @p device, with one share for the caller.
    SharedGraph& create(RecordedDevice& device)
    {
        return *SharedGraph::create(device.queue(QueueOrder::OutOfOrder, true)).value();
    }

    /// @brief Gives a copy to whatever records @p queue.
    void record_copy(SharedQueue& queue)
    {
        const auto recorder = queue.recorder();
        ASSERT_NE(recorder, nullptr);
        EventTicket ticket;
        ASSERT_EQ(recorder->record(
                      [](Runtime::GraphStream& stream)
                      {
                          return stream.issue(Runtime::CopyCommand{nullptr, nullptr, 8});
                      },
                      {}, ticket),
                  Status::Ok);
    }
} // namespace

TEST(Small_SharedGraph, AddsNodesThatWaitForNothingThroughItsOwnQueue)
{
    RecordedDevice device;
    SharedGraph& graph = create(device);
    record_copy(graph.nodes());
    record_copy(graph.nodes());
    const Runtime::Graph copy = graph.copy();
    ASSERT_EQ(copy.nodes().size(), 2U);
    EXPECT_TRUE(copy.earlier_than(copy.nodes()[1]).empty());
    graph.release();
}

TEST(Small_SharedGraph, GetsTheCommandsOfAQueueWhileItRecords)
{
    RecordedDevice device;
    const QueueShare queue = device.queue(QueueOrder::InOrder);
    SharedGraph& graph = create(device);
    ASSERT_EQ(graph.start_recording(*queue.get()), Status::Ok);
    EXPECT_EQ(graph.start_recording(*queue.get()), Status::Ok);
    record_copy(*queue.get());
    ASSERT_EQ(graph.stop_recording(*queue.get()), Status::Ok);
    EXPECT_EQ(queue.get()->recorder(), nullptr);
    EXPECT_EQ(graph.copy().nodes().size(), 1U);
    graph.release();
}

TEST(Small_SharedGraph, LetsAnInOrderQueueGoOnBehindItsLastNode)
{
    RecordedDevice device;
    const QueueShare queue = device.queue(QueueOrder::InOrder);
    SharedGraph& graph = create(device);
    for (int session = 0; session < 2; ++session)
    {
        ASSERT_EQ(graph.start_recording(*queue.get()), Status::Ok);
        record_copy(*queue.get());
        ASSERT_EQ(graph.stop_recording(*queue.get()), Status::Ok);
    }
    const Runtime::Graph copy = graph.copy();
    ASSERT_EQ(copy.nodes().size(), 2U);
    EXPECT_EQ(copy.earlier_than(copy.nodes()[1]).size(), 1U);
    graph.release();
}

TEST(Small_SharedGraph, RefusesAQueueOfAnotherDeviceOrOfAnotherGraph)
{
    RecordedDevice device;
    RecordedDevice other;
    const QueueShare foreign = other.queue(QueueOrder::InOrder);
    const QueueShare queue = device.queue(QueueOrder::InOrder);
    SharedGraph& first = create(device);
    SharedGraph& second = create(device);
    EXPECT_EQ(first.start_recording(*foreign.get()), Status::GraphMisuse);
    ASSERT_EQ(first.start_recording(*queue.get()), Status::Ok);
    EXPECT_EQ(second.start_recording(*queue.get()), Status::GraphMisuse);
    EXPECT_EQ(second.stop_recording(*queue.get()), Status::GraphMisuse);
    EXPECT_NE(queue.get()->recorder(), nullptr);
    first.release();
    second.release();
}

TEST(Small_SharedGraph, LeavesAQueueAloneThatDoesNotRecord)
{
    RecordedDevice device;
    const QueueShare queue = device.queue(QueueOrder::InOrder);
    SharedGraph& graph = create(device);
    EXPECT_EQ(graph.stop_recording(*queue.get()), Status::Ok);
    graph.release();
}

TEST(Small_SharedGraph, EndsEveryRecordingWithItsLastShare)
{
    RecordedDevice device;
    const QueueShare queue = device.queue(QueueOrder::InOrder);
    SharedGraph& graph = create(device);
    ASSERT_EQ(graph.start_recording(*queue.get()), Status::Ok);
    graph.retain();
    graph.release();
    EXPECT_NE(queue.get()->recorder(), nullptr);
    graph.release();
    EXPECT_EQ(queue.get()->recorder(), nullptr);
}

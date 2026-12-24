/**************************************************************************/
/* test_shared_executable.cpp                                             */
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
 * @file test_shared_executable.cpp
 * @brief Tests the order of launches, updates and the end of a graph that threads share.
 * @author Mustafa Garip
 * @see tests/api/shared_graphs/README.md
 */

#include <SushiSYCL/shared_graphs/shared_executable.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <utility>

#include <SushiSYCL/graph/graph_capability.hpp>

#include "recorded_device.hpp"

using namespace SushiSYCL;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns @p graph for @p device, with one share for the caller.
    SharedExecutable& create(RecordedDevice& device, Runtime::Graph graph, GraphUpdates updates)
    {
        return *SharedExecutable::create(device.device(), std::move(graph), updates,
                                         device.retired())
                    .value();
    }

    /// @brief Launches @p graph in @p queue and returns how many commands the launch named.
    std::size_t names_at_launch(SharedExecutable& graph, const KeptQueue& queue)
    {
        std::size_t named = 0;
        EventTicket ticket;
        EXPECT_EQ(graph.launch_on(*queue.get(), {}, ticket,
                                  [&](const Runtime::GraphLaunchCommand& command,
                                      const Dependencies& behind, EventTicket& given)
                                  {
                                      named = behind.count;
                                      return queue.get()->issue(command, behind, given);
                                  }),
                  Status::Ok);
        return named;
    }

    /// @brief Launches @p graph in @p queue and returns the answer.
    Status launch(SharedExecutable& graph, const KeptQueue& queue)
    {
        EventTicket ticket;
        return graph.launch_on(*queue.get(), {}, ticket, issue_in(queue));
    }

    /// @brief Builds graphs of a device that takes the commands of no update, and counts them.
    class RefusingGraphs final : public Runtime::GraphCapability
    {
            /// @brief Is a graph that launches nothing.
            class RefusingGraph final : public Runtime::ExecutableGraph
            {
                public:
                    Status launch(Runtime::Stream&) override
                    {
                        return Status::Ok;
                    }

                    Result<Runtime::UpdateOutcome> update(const Runtime::Graph&) override
                    {
                        return Status::Unsupported;
                    }
            };

        public:
            Result<std::unique_ptr<Runtime::ExecutableGraph>> build(const Runtime::Graph&) override
            {
                ++built_;
                return std::unique_ptr<Runtime::ExecutableGraph>(std::make_unique<RefusingGraph>());
            }

            /// @brief Returns how many graphs it has built.
            [[nodiscard]] int built() const noexcept
            {
                return built_;
            }

        private:
            int built_ = 0;
    };
} // namespace

TEST(Small_SharedExecutable, PutsALaunchBehindTheOneBefore)
{
    RecordedDevice device;
    const KeptQueue first = device.queue(QueueOrder::InOrder);
    const KeptQueue second = device.queue(QueueOrder::InOrder);
    SharedExecutable& graph = create(device, copy_graph(8), GraphUpdates::Refused);
    EXPECT_EQ(names_at_launch(graph, first), 0U);
    EXPECT_EQ(names_at_launch(graph, first), 0U);
    EXPECT_EQ(names_at_launch(graph, second), 1U);
    graph.release();
}

TEST(Small_SharedExecutable, PutsALaunchInAnOutOfOrderQueueBehindTheOneBefore)
{
    RecordedDevice device;
    const KeptQueue queue = device.queue(QueueOrder::OutOfOrder);
    SharedExecutable& graph = create(device, copy_graph(8), GraphUpdates::Refused);
    EXPECT_EQ(names_at_launch(graph, queue), 0U);
    EXPECT_EQ(names_at_launch(graph, queue), 1U);
    graph.release();
}

TEST(Small_SharedExecutable, RefusesAQueueOfAnotherDevice)
{
    RecordedDevice device;
    RecordedDevice other;
    const KeptQueue queue = other.queue(QueueOrder::InOrder);
    SharedExecutable& graph = create(device, copy_graph(8), GraphUpdates::Refused);
    EXPECT_EQ(launch(graph, queue), Status::GraphMisuse);
    graph.release();
}

TEST(Small_SharedExecutable, RefusesAnUpdateItWasNotMadeFor)
{
    RecordedDevice device;
    RecordedDevice other;
    SharedExecutable& fixed = create(device, copy_graph(8), GraphUpdates::Refused);
    EXPECT_EQ(fixed.update(device.device(), copy_graph(16)), Status::GraphMisuse);
    fixed.release();
    SharedExecutable& graph = create(device, copy_graph(8), GraphUpdates::Allowed);
    EXPECT_EQ(graph.update(other.device(), copy_graph(16)), Status::GraphMisuse);
    EXPECT_EQ(graph.update(device.device(), borrowing_graph()), Status::TopologyMismatch);
    graph.release();
}

TEST(Small_SharedExecutable, LaunchesTheCommandsOfItsLastUpdate)
{
    RecordedDevice device;
    const KeptQueue queue = device.queue(QueueOrder::InOrder);
    SharedExecutable& graph = create(device, copy_graph(8), GraphUpdates::Allowed);
    ASSERT_EQ(launch(graph, queue), Status::Ok);
    ASSERT_EQ(graph.update(device.device(), copy_graph(16)), Status::Ok);
    ASSERT_EQ(launch(graph, queue), Status::Ok);
    EXPECT_EQ(device.recording().calls.front(), "copy 8");
    EXPECT_EQ(device.recording().calls.back(), "copy 16");
    graph.release();
}

TEST(Small_SharedExecutable, BuildsNoGraphOfCommandsTheDeviceRefused)
{
    RefusingGraphs graphs;
    RecordedDevice device;
    device.context().offer<Runtime::GraphCapability>(graphs);
    const KeptQueue queue = device.queue(QueueOrder::InOrder);
    SharedExecutable& graph = create(device, copy_graph(8), GraphUpdates::Allowed);
    EXPECT_EQ(graph.update(device.device(), copy_graph(16)), Status::Unsupported);
    EXPECT_EQ(graphs.built(), 1);
    EXPECT_EQ(launch(graph, queue), Status::Ok);
    graph.release();
}

TEST(Small_SharedExecutable, KeepsMemoryThatALaunchBeforeTheUpdateUses)
{
    RecordedDevice device;
    const KeptQueue queue = device.queue(QueueOrder::InOrder);
    SharedExecutable& graph = create(device, borrowing_graph(), GraphUpdates::Allowed);
    ASSERT_EQ(launch(graph, queue), Status::Ok);
    ASSERT_EQ(graph.update(device.device(), borrowing_graph()), Status::Ok);
    EXPECT_EQ(device.context().memory().live(), 2U);
    device.recording().is_reached = true;
    device.retired().collect();
    EXPECT_EQ(device.context().memory().live(), 1U);
    graph.release();
}

TEST(Small_SharedExecutable, EndsAfterItsLaunchesWithoutBlockingWhoLetsGo)
{
    RecordedDevice device;
    const KeptQueue queue = device.queue(QueueOrder::InOrder);
    SharedExecutable& graph = create(device, borrowing_graph(), GraphUpdates::Refused);
    ASSERT_EQ(launch(graph, queue), Status::Ok);
    graph.retain();
    graph.release();
    graph.release();
    EXPECT_EQ(device.context().memory().live(), 1U);
    EXPECT_EQ(device.recording().waits, 0);
    device.recording().is_reached = true;
    device.retired().collect();
    EXPECT_EQ(device.context().memory().live(), 0U);
}

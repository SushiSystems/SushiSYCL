/**************************************************************************/
/* test_launched_graph.cpp                                                */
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
 * @file test_launched_graph.cpp
 * @brief Tests when a graph and what its kernels borrow end.
 * @author Mustafa Garip
 * @see tests/api/shared_graphs/README.md
 */

#include <SushiSYCL/shared_graphs/launched_graph.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <utility>

#include <SushiSYCL/graph/graph_capability.hpp>

#include "recorded_device.hpp"

using namespace SushiSYCL;
using namespace SushiSYCL::Api;
using SushiSYCL::Runtime::UpdateOutcome;

namespace
{
    /// @brief Builds graphs whose updates fail.
    class StubbornGraphs final : public Runtime::GraphCapability
    {
            /// @brief Launches nothing and breaks at an update.
            class StubbornGraph final : public Runtime::ExecutableGraph
            {
                public:
                    Status launch(Runtime::Stream&) override
                    {
                        return Status::Ok;
                    }

                    Result<UpdateOutcome> update(const Runtime::Graph&) override
                    {
                        return UpdateOutcome::Broken;
                    }
            };

        public:
            Result<std::unique_ptr<Runtime::ExecutableGraph>> build(const Runtime::Graph&) override
            {
                return std::unique_ptr<Runtime::ExecutableGraph>(std::make_unique<StubbornGraph>());
            }
    };

    /// @brief Returns @p graph for @p device, not launched yet.
    std::unique_ptr<LaunchedGraph> build(RecordedDevice& device, Runtime::Graph graph)
    {
        return LaunchedGraph::build(device.device(), std::move(graph), {}).value();
    }

    /// @brief Launches @p graph in @p queue.
    void launch(LaunchedGraph& graph, const KeptQueue& queue)
    {
        EventTicket ticket;
        ASSERT_EQ(queue.get()->issue(graph.command(), {}, ticket), Status::Ok);
        graph.note({queue, ticket});
    }
} // namespace

TEST(Small_LaunchedGraph, HasDrainedWhenItsLastLaunchHasEnded)
{
    RecordedDevice device;
    const KeptQueue queue = device.queue(QueueOrder::InOrder);
    const auto graph = build(device, copy_graph(8));
    EXPECT_EQ(graph->drain_state(), DrainState::Drained);
    launch(*graph, queue);
    EXPECT_EQ(graph->drain_state(), DrainState::Running);
    device.recording().is_reached = true;
    EXPECT_EQ(graph->drain_state(), DrainState::Drained);
}

TEST(Small_LaunchedGraph, WaitsForItsLastLaunchBeforeItFreesItsMemory)
{
    RecordedDevice device;
    const KeptQueue queue = device.queue(QueueOrder::InOrder);
    auto graph = build(device, borrowing_graph());
    EXPECT_EQ(device.context().memory().live(), 1U);
    launch(*graph, queue);
    graph.reset();
    EXPECT_EQ(device.recording().waits, 1);
    EXPECT_EQ(device.context().memory().live(), 0U);
}

TEST(Small_LaunchedGraph, TakesOtherCommandsInPlace)
{
    RecordedDevice device;
    const KeptQueue queue = device.queue(QueueOrder::InOrder);
    const auto graph = build(device, copy_graph(8));
    launch(*graph, queue);
    ASSERT_EQ(graph->update(copy_graph(16)).value(), UpdateOutcome::Taken);
    launch(*graph, queue);
    EXPECT_EQ(device.recording().calls.back(), "copy 16");
}

TEST(Small_LaunchedGraph, LeavesWhatItsLaunchesUseToANewObject)
{
    RecordedDevice device;
    const auto borrowing = build(device, borrowing_graph());
    EXPECT_EQ(borrowing->update(borrowing_graph()).value(), UpdateOutcome::Untaken);
    const auto graph = build(device, copy_graph(8));
    {
        const Runtime::GraphLaunchCommand held = graph->command();
        EXPECT_EQ(graph->update(copy_graph(16)).value(), UpdateOutcome::Untaken);
    }
    EXPECT_FALSE(graph->is_broken());
    EXPECT_EQ(graph->update(copy_graph(16)).value(), UpdateOutcome::Taken);
}

TEST(Small_LaunchedGraph, StaysBrokenAfterAnUpdateThatFailedHalfWay)
{
    RecordedDevice device;
    StubbornGraphs graphs;
    device.context().offer<Runtime::GraphCapability>(graphs);
    const auto graph = build(device, copy_graph(8));
    EXPECT_FALSE(graph->is_broken());
    EXPECT_EQ(graph->update(copy_graph(16)).value(), UpdateOutcome::Broken);
    EXPECT_EQ(graph->update(copy_graph(16)).value(), UpdateOutcome::Untaken);
    EXPECT_TRUE(graph->is_broken());
}

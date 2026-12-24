/**************************************************************************/
/* test_replayed_graph.cpp                                                */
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
 * @file test_replayed_graph.cpp
 * @brief Tests how a graph runs on a backend without graphs.
 * @author Mustafa Garip
 * @see tests/runtime/graph/README.md
 */

#include <SushiSYCL/graph/replayed_graph.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/recording_backend/recording_stream.hpp>

#include "graph_commands.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::Recording;
using SushiSYCL::RecordingBackend::RecordingStream;

namespace
{
    /// @brief Returns a graph of a kernel over @p items work-items, nothing, and a copy.
    Graph graph_over(std::uint64_t items)
    {
        Graph graph;
        graph.add(kernel_node(items), {});
        graph.add(EmptyNode{}, {});
        graph.add(copy_node(8), {});
        return graph;
    }
} // namespace

TEST(Small_ReplayedGraph, GivesTheNodesInTheirOrderAtEveryLaunch)
{
    Recording recording;
    RecordingStream stream(recording);
    const Graph graph = graph_over(4);
    ReplayedGraph replayed(graph);
    ASSERT_EQ(replayed.launch(stream), Status::Ok);
    ASSERT_EQ(replayed.launch(stream), Status::Ok);
    EXPECT_EQ(recording.calls,
              (std::vector<std::string>{"launch 4", "copy 8", "launch 4", "copy 8"}));
}

TEST(Small_ReplayedGraph, StopsAtTheFirstNodeTheStreamRefuses)
{
    Recording recording;
    recording.answers = {Status::BackendFailure};
    RecordingStream stream(recording);
    const Graph graph = graph_over(4);
    EXPECT_EQ(ReplayedGraph(graph).launch(stream), Status::BackendFailure);
    EXPECT_EQ(recording.calls.size(), 1U);
}

TEST(Small_ReplayedGraph, LaunchesTheCommandsOfAnUpdate)
{
    Recording recording;
    RecordingStream stream(recording);
    const Graph before = graph_over(4);
    const Graph after = graph_over(5);
    ReplayedGraph replayed(before);
    ASSERT_EQ(replayed.update(after).value(), UpdateOutcome::Taken);
    ASSERT_EQ(replayed.launch(stream), Status::Ok);
    EXPECT_EQ(recording.calls.front(), "launch 5");
}

/**************************************************************************/
/* test_graph_stream.cpp                                                  */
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
 * @file test_graph_stream.cpp
 * @brief Tests how the commands of one submission become nodes.
 * @author Mustafa Garip
 * @see tests/runtime/graph/README.md
 */

#include <SushiSYCL/graph/graph_stream.hpp>

#include <gtest/gtest.h>

#include <variant>
#include <vector>

#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/recording_backend/recording_marker.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

#include "graph_commands.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Returns the nodes that the node @p index of @p graph waits for.
    std::vector<NodeIndex> earlier_than(const Graph& graph, NodeIndex index)
    {
        const auto earlier = graph.earlier_than(graph.nodes()[index]);
        return {earlier.begin(), earlier.end()};
    }
} // namespace

TEST(Small_GraphStream, PutsTheCommandsOfASubmissionBehindEachOther)
{
    Graph graph;
    const NodeIndex before = graph.add(EmptyNode{}, {});
    GraphStream stream(graph, {before});
    ASSERT_EQ(stream.issue(copy_node(8)), Status::Ok);
    ASSERT_EQ(stream.set(nullptr, {0, 4}, 3), Status::Ok);
    EXPECT_EQ(stream.finish().value(), 2U);
    EXPECT_EQ(earlier_than(graph, 1), (std::vector<NodeIndex>{before}));
    EXPECT_EQ(earlier_than(graph, 2), (std::vector<NodeIndex>{1}));
}

TEST(Small_GraphStream, AddsAnEmptyNodeForASubmissionWithoutACommand)
{
    Graph graph;
    GraphStream stream(graph, {});
    EXPECT_EQ(stream.finish().value(), 0U);
    ASSERT_EQ(graph.nodes().size(), 1U);
    EXPECT_TRUE(std::holds_alternative<EmptyNode>(graph.nodes()[0].command));
}

TEST(Small_GraphStream, CopiesTheKernelObject)
{
    Graph graph;
    GraphStream stream(graph, {});
    const BorrowingKernel kernel;
    ASSERT_EQ(stream.launch(launch_of(kernel, 4)), Status::Ok);
    const auto& node = std::get<KernelNode>(graph.nodes()[0].command);
    EXPECT_NE(node.launch->launch().argument, &kernel);
    EXPECT_EQ(node.launch->launch().global_range[2], 4U);
}

TEST(Small_GraphStream, LendsMemoryToTheNextKernelAlone)
{
    Graph graph;
    GraphStream stream(graph, {});
    const BorrowingKernel kernel;
    stream.lend(loan_of(2, 100));
    ASSERT_EQ(stream.launch(launch_of(kernel, 4)), Status::Ok);
    ASSERT_EQ(stream.launch(launch_of(kernel, 4)), Status::Ok);
    EXPECT_EQ(std::get<KernelNode>(graph.nodes()[0].command).scratch.bytes, 100U);
    EXPECT_FALSE(std::get<KernelNode>(graph.nodes()[1].command).scratch.place);
}

TEST(Small_GraphStream, RefusesMarkers)
{
    Graph graph;
    GraphStream stream(graph, {});
    SushiSYCL::RecordingBackend::Recording recording;
    SushiSYCL::RecordingBackend::RecordingMarker marker(recording, 1, MarkerTiming::Untimed);
    EXPECT_EQ(stream.record(marker), Status::Unsupported);
    EXPECT_EQ(stream.wait_for(marker), Status::Unsupported);
    EXPECT_TRUE(graph.nodes().empty());
}

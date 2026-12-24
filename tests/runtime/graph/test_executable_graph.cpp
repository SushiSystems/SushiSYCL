/**************************************************************************/
/* test_executable_graph.cpp                                              */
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
 * @file test_executable_graph.cpp
 * @brief Tests who builds the form of a graph that a device launches.
 * @author Mustafa Garip
 * @see tests/runtime/graph/README.md
 */

#include <SushiSYCL/graph/executable_graph.hpp>

#include <gtest/gtest.h>

#include <memory>

#include <SushiSYCL/graph/graph_capability.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/recording_backend/recording_stream.hpp>

#include "graph_commands.hpp"

using namespace SushiSYCL;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Refuses every graph and remembers that it was asked.
    class RefusingGraphs final : public GraphCapability
    {
        public:
            Result<std::unique_ptr<ExecutableGraph>> build(const Graph&) override
            {
                was_asked = true;
                return Status::BackendFailure;
            }

            bool was_asked = false; /**< Says whether somebody wanted a graph. */
    };
} // namespace

TEST(Small_ExecutableGraph, ComesFromTheBackendThatHasGraphs)
{
    RecordingBackend::RecordingContext context;
    RefusingGraphs graphs;
    context.offer<GraphCapability>(graphs);
    const Graph graph;
    EXPECT_EQ(build_executable(context, graph).status(), Status::BackendFailure);
    EXPECT_TRUE(graphs.was_asked);
}

TEST(Small_ExecutableGraph, GivesTheNodesToAStreamWithoutABackendsHelp)
{
    RecordingBackend::RecordingContext context;
    Graph graph;
    graph.add(copy_node(8), {});
    const auto executable = build_executable(context, graph);
    ASSERT_TRUE(executable);
    RecordingBackend::RecordingStream stream(context.recording());
    EXPECT_EQ(executable.value()->launch(stream), Status::Ok);
    EXPECT_EQ(context.recording().calls.back(), "copy 8");
}

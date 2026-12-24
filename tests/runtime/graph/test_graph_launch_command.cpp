/**************************************************************************/
/* test_graph_launch_command.cpp                                          */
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
 * @file test_graph_launch_command.cpp
 * @brief Tests that a kept launch of a graph keeps the graph.
 * @author Mustafa Garip
 * @see tests/runtime/graph/README.md
 */

#include <SushiSYCL/graph/graph_launch_command.hpp>

#include <gtest/gtest.h>

#include <memory>

#include <SushiSYCL/graph/replayed_graph.hpp>
#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/recording_backend/recording_stream.hpp>
#include <SushiSYCL/submission/command.hpp>

#include "graph_commands.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

static_assert(Command<GraphLaunchCommand>);

TEST(Small_GraphLaunchCommand, KeepsTheGraphUntilTheStreamHasIt)
{
    Graph graph;
    graph.add(copy_node(8), {});
    auto executable = std::make_shared<ReplayedGraph>(graph);
    const std::weak_ptr<ReplayedGraph> watched = executable;
    SushiSYCL::RecordingBackend::Recording recording;
    SushiSYCL::RecordingBackend::RecordingStream stream(recording);
    {
        const GraphLaunchCommand kept = GraphLaunchCommand{std::move(executable)}.held();
        EXPECT_EQ(watched.use_count(), 1);
        EXPECT_EQ(kept.run(stream), Status::Ok);
    }
    EXPECT_TRUE(watched.expired());
    EXPECT_EQ(recording.calls.back(), "copy 8");
}

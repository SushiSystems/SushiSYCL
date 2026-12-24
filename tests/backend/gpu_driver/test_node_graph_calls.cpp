/**************************************************************************/
/* test_node_graph_calls.cpp                                              */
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
 * @file test_node_graph_calls.cpp
 * @brief Tests how a graph is built, launched and changed node by node.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/node_graph_calls.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include "driver_record.hpp"
#include "recording_graphs.hpp"

using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;
using SushiSYCL::Runtime::UpdateOutcome;

namespace
{
    using Calls = std::vector<std::string>;

    /// @brief Returns a graph with a copy of @p copied bytes, a set of @p set elements behind it,
    /// and a node without work behind both.
    DriverGraph graph_of(std::size_t copied, std::size_t set)
    {
        DriverGraph graph;
        graph.nodes = {{ByteCopy{nullptr, nullptr, copied}, 0, 0},
                       {ByteSet{nullptr, {}, set}, 0, 1},
                       {std::monostate{}, 1, 2}};
        graph.edges = {0, 0, 1};
        return graph;
    }

    /// @brief Builds the graph of each test and forgets the calls for it.
    class Small_NodeGraph : public testing::Test
    {
        protected:
            void SetUp() override
            {
                built_ = calls_.build(now_).value();
                record_.calls.clear();
            }

            DriverRecord record_;
            RecordingGraphs calls_{record_};
            DriverGraph now_ = graph_of(16, 4);
            std::unique_ptr<BuiltGraph> built_;
    };
} // namespace

TEST(Small_NodeGraphCalls, AddsEveryNodeBehindTheOnesItWaitsFor)
{
    DriverRecord record;
    RecordingGraphs calls(record);
    const DriverGraph graph = graph_of(16, 4);
    ASSERT_TRUE(calls.build(graph));
    EXPECT_EQ(record.calls,
              (Calls{"create_graph", "add_node copy 16", "add_node set 4 <1",
                     "add_node nothing <1 <2", "prepare", "destroy_launch", "destroy_graph"}));
}

TEST(Small_NodeGraphCalls, DestroysTheGraphWhenANodeIsRefused)
{
    DriverRecord record;
    record.failures["add_node"] = Status::OutOfDeviceMemory;
    RecordingGraphs calls(record);
    EXPECT_EQ(calls.build(graph_of(16, 4)).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(record.calls, (Calls{"create_graph", "add_node copy 16", "destroy_graph"}));
}

TEST(Small_NodeGraphCalls, DestroysTheGraphWhenItCannotBePrepared)
{
    DriverRecord record;
    record.failures["prepare"] = Status::BackendFailure;
    RecordingGraphs calls(record);
    EXPECT_EQ(calls.build(DriverGraph{}).status(), Status::BackendFailure);
    EXPECT_EQ(record.calls, (Calls{"create_graph", "prepare", "destroy_graph"}));
}

TEST_F(Small_NodeGraph, LaunchesWithOneCall)
{
    EXPECT_EQ(built_->launch(StreamHandle{1}), Status::Ok);
    EXPECT_EQ(record_.calls, Calls{"launch_graph"});
}

TEST_F(Small_NodeGraph, ReplacesOnlyTheCommandsThatDiffer)
{
    EXPECT_EQ(built_->update(now_, graph_of(16, 8)), UpdateOutcome::Taken);
    EXPECT_EQ(record_.calls, Calls{"replace 2 set 8"});
}

TEST_F(Small_NodeGraph, ChangesNothingWhenOneCommandCannotBeReplaced)
{
    record_.replaces_commands = false;
    EXPECT_EQ(built_->update(now_, graph_of(32, 8)), UpdateOutcome::Untaken);
    EXPECT_EQ(record_.calls, Calls{});
}

TEST_F(Small_NodeGraph, ChangesNothingWhenACommandIsOfAnotherKind)
{
    DriverGraph next = now_;
    next.nodes[0].command = RowCopy{};
    EXPECT_EQ(built_->update(now_, next), UpdateOutcome::Untaken);
    EXPECT_EQ(record_.calls, Calls{});
}

TEST_F(Small_NodeGraph, IsBrokenByAnUpdateThatFailsHalfWay)
{
    record_.failures["replace"] = Status::Unsupported;
    EXPECT_EQ(built_->update(now_, graph_of(32, 8)), UpdateOutcome::Broken);
    EXPECT_EQ(record_.calls, Calls{"replace 1 copy 32"});
}

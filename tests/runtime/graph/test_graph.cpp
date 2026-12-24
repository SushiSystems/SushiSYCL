/**************************************************************************/
/* test_graph.cpp                                                         */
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
 * @file test_graph.cpp
 * @brief Tests how a graph keeps nodes and when two of them have the same topology.
 * @author Mustafa Garip
 * @see tests/runtime/graph/README.md
 */

#include <SushiSYCL/graph/graph.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "graph_commands.hpp"

using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Returns a copy and a kernel behind it, whose sizes are @p size and @p items.
    Graph copy_then_kernel(std::size_t size, std::uint64_t items)
    {
        Graph graph;
        const NodeIndex copy = graph.add(copy_node(size), {});
        graph.add(kernel_node(items), std::vector{copy});
        return graph;
    }
} // namespace

TEST(Small_Graph, NumbersNodesAndKeepsWhatEachWaitsFor)
{
    Graph graph;
    const NodeIndex first = graph.add(copy_node(1), {});
    const NodeIndex second = graph.add(copy_node(2), {});
    const NodeIndex third = graph.add(EmptyNode{}, std::vector{first, second});
    EXPECT_EQ(third, 2U);
    ASSERT_EQ(graph.nodes().size(), 3U);
    EXPECT_TRUE(graph.earlier_than(graph.nodes()[second]).empty());
    const auto earlier = graph.earlier_than(graph.nodes()[third]);
    EXPECT_EQ(std::vector(earlier.begin(), earlier.end()), (std::vector{first, second}));
}

TEST(Small_Graph, ForgetsTheNodesAfterACount)
{
    Graph graph = copy_then_kernel(8, 4);
    graph.cut_to(1);
    ASSERT_EQ(graph.nodes().size(), 1U);
    const NodeIndex next = graph.add(EmptyNode{}, std::vector<NodeIndex>{0});
    EXPECT_EQ(next, 1U);
    EXPECT_EQ(graph.earlier_than(graph.nodes()[next]).size(), 1U);
}

TEST(Small_Graph, HasTheTopologyOfOneWithOtherAddressesAndRanges)
{
    EXPECT_TRUE(copy_then_kernel(8, 4).has_topology_of(copy_then_kernel(16, 5)));
}

TEST(Small_Graph, DiffersFromOneWithAnotherKindOfNode)
{
    Graph other;
    const NodeIndex first = other.add(copy_node(8), {});
    other.add(EmptyNode{}, std::vector{first});
    EXPECT_FALSE(copy_then_kernel(8, 4).has_topology_of(other));
}

TEST(Small_Graph, DiffersFromOneWhoseNodesWaitForOthers)
{
    Graph other;
    other.add(copy_node(8), {});
    other.add(kernel_node(4), {});
    EXPECT_FALSE(copy_then_kernel(8, 4).has_topology_of(other));
}

TEST(Small_Graph, SharesKernelObjectsWithItsCopyUntilOneIsReplaced)
{
    const Graph first = copy_then_kernel(8, 4);
    Graph second = first;
    const auto launch_in = [](const Graph& graph)
    {
        return std::get<KernelNode>(graph.nodes()[1].command).launch;
    };
    EXPECT_EQ(launch_in(first), launch_in(second));
    second.replace_launch(1, kernel_node(4).launch);
    EXPECT_NE(launch_in(first), launch_in(second));
}

/**************************************************************************/
/* test_graph_scratch.cpp                                                 */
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
 * @file test_graph_scratch.cpp
 * @brief Tests what the kernels of a graph borrow and for how long.
 * @author Mustafa Garip
 * @see tests/runtime/graph/README.md
 */

#include <SushiSYCL/graph/graph_scratch.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <variant>

#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

#include "graph_commands.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

/// @brief Holds a heap over a recording.
class Small_GraphScratch : public testing::Test
{
    protected:
        /// @brief Returns the memory the kernel of the node @p index of @p graph knows.
        static ScratchBlock block_of(const Graph& graph, NodeIndex index)
        {
            const auto& node = std::get<KernelNode>(graph.nodes()[index].command);
            return static_cast<const BorrowingKernel*>(node.launch->launch().argument)->block;
        }

        SushiSYCL::RecordingBackend::RecordingContext context_;
        UsmHeap heap_{context_};
};

TEST_F(Small_GraphScratch, AllocatesNothingForKernelsThatBorrowNothing)
{
    Graph graph;
    graph.add(kernel_node(4), {});
    const auto scratch = GraphScratch::lend_to(graph, context_, heap_);
    ASSERT_TRUE(scratch);
    EXPECT_TRUE(scratch.value().is_empty());
    EXPECT_EQ(context_.memory().live(), 0U);
}

TEST_F(Small_GraphScratch, GivesEachKernelABlockOfItsOwn)
{
    Graph graph;
    graph.add(kernel_node(4, loan_of(3, 100)), {});
    graph.add(copy_node(8), {});
    graph.add(kernel_node(4, loan_of(0, 10)), {});
    const auto scratch = GraphScratch::lend_to(graph, context_, heap_);
    ASSERT_TRUE(scratch);
    const auto* const first = static_cast<const std::byte*>(block_of(graph, 0).bytes);
    const auto* const second = static_cast<const std::byte*>(block_of(graph, 2).bytes);
    ASSERT_NE(first, nullptr);
    EXPECT_GE(second, first + 100);
    EXPECT_EQ(context_.memory().live(), 1U);
}

TEST_F(Small_GraphScratch, WaitsUntilTheCountersAreZero)
{
    Graph graph;
    graph.add(kernel_node(4, loan_of(3, 0)), {});
    graph.add(kernel_node(4, loan_of(0, 10)), {});
    ASSERT_TRUE(GraphScratch::lend_to(graph, context_, heap_));
    EXPECT_EQ(std::ranges::count(context_.recording().calls, std::string("set 3")), 1);
    EXPECT_EQ(context_.recording().calls.size(), 1U);
    EXPECT_EQ(context_.recording().synchronisations, 1);
}

TEST_F(Small_GraphScratch, LeavesTheObjectsOfAnotherCopyOfTheGraphAlone)
{
    Graph graph;
    graph.add(kernel_node(4, loan_of(3, 100)), {});
    const Graph copy = graph;
    const auto scratch = GraphScratch::lend_to(graph, context_, heap_);
    ASSERT_TRUE(scratch);
    EXPECT_EQ(block_of(copy, 0).bytes, nullptr);
}

TEST_F(Small_GraphScratch, FreesTheMemoryAtItsEnd)
{
    Graph graph;
    graph.add(kernel_node(4, loan_of(3, 100)), {});
    {
        const auto scratch = GraphScratch::lend_to(graph, context_, heap_);
        ASSERT_TRUE(scratch);
        EXPECT_EQ(context_.memory().live(), 1U);
    }
    EXPECT_EQ(context_.memory().live(), 0U);
}

TEST_F(Small_GraphScratch, WaitsForTheStreamAndFreesTheMemoryAfterAFailure)
{
    context_.recording().answers = {Status::BackendFailure};
    Graph graph;
    graph.add(kernel_node(4, loan_of(3, 100)), {});
    EXPECT_EQ(GraphScratch::lend_to(graph, context_, heap_).status(), Status::BackendFailure);
    EXPECT_EQ(context_.recording().synchronisations, 1);
    EXPECT_EQ(context_.memory().live(), 0U);
}

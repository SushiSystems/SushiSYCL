/**************************************************************************/
/* test_open_graph.cpp                                                    */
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
 * @file test_open_graph.cpp
 * @brief Tests that a graph under construction has a number and can be copied.
 * @author Mustafa Garip
 * @see tests/api/graph_recording/README.md
 */

#include <SushiSYCL/graph_recording/open_graph.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/graph/graph_node.hpp>

using SushiSYCL::Api::OpenGraph;
using namespace SushiSYCL::Runtime;

TEST(Small_OpenGraph, HasANumberOfItsOwn)
{
    const OpenGraph first;
    const OpenGraph second;
    EXPECT_NE(first.number(), second.number());
    EXPECT_EQ(first.number() >> 31, 0U);
}

TEST(Small_OpenGraph, IsCopiedAsItIsAtThatMoment)
{
    OpenGraph open;
    const auto add_node = [](Graph& graph)
    {
        return graph.add(EmptyNode{}, {});
    };
    EXPECT_EQ(open.change(add_node), 0U);
    const Graph copy = open.copy();
    EXPECT_EQ(open.change(add_node), 1U);
    EXPECT_EQ(copy.nodes().size(), 1U);
    EXPECT_EQ(open.copy().nodes().size(), 2U);
}

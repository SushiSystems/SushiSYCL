/**************************************************************************/
/* test_graph_properties.cpp                                              */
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
 * @file test_graph_properties.cpp
 * @brief Tests the properties of graphs and of their nodes.
 * @author Mustafa Garip
 * @see tests/extension/oneapi_graph/README.md
 */

#include <SushiSYCL/oneapi_graph/graph_properties.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/oneapi_graph/command_graph.hpp>

namespace experimental = sycl::ext::oneapi::experimental;
using experimental::command_graph;
using experimental::graph_state;
using experimental::property::graph::updatable;
using experimental::property::node::depends_on;

static_assert(sycl::is_property_v<updatable> && sycl::is_property_v<depends_on>);
static_assert(sycl::is_property_of_v<updatable, command_graph<graph_state::executable>>);
static_assert(!sycl::is_property_of_v<updatable, command_graph<graph_state::modifiable>>);
static_assert(sycl::is_property_of_v<depends_on, experimental::node>);

TEST(Medium_GraphProperties, HoldTheNodesGivenOneByOneOrInAList)
{
    command_graph graph{sycl::queue(sycl::cpu_selector_v)};
    const experimental::node first = graph.add();
    const experimental::node second = graph.add();
    const std::vector<experimental::node> both{first, second};
    EXPECT_EQ(depends_on(first, second).get_dependencies(), both);
    EXPECT_EQ(depends_on(both).get_dependencies(), both);
    EXPECT_TRUE(depends_on().get_dependencies().empty());
}

TEST(Medium_GraphProperties, TravelInAPropertyList)
{
    command_graph graph{sycl::queue(sycl::cpu_selector_v)};
    const experimental::node first = graph.add();
    const sycl::property_list properties{depends_on(first)};
    ASSERT_TRUE(properties.has_property<depends_on>());
    EXPECT_FALSE(properties.has_property<updatable>());
    EXPECT_EQ(properties.get_property<depends_on>().get_dependencies().front(), first);
}

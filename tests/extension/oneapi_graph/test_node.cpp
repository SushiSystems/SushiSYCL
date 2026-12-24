/**************************************************************************/
/* test_node.cpp                                                          */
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
 * @file test_node.cpp
 * @brief Tests that a node is named by its command.
 * @author Mustafa Garip
 * @see tests/extension/oneapi_graph/README.md
 */

#include <SushiSYCL/oneapi_graph/node.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <optional>
#include <type_traits>

#include <SushiSYCL/event_tickets/recorded_ticket.hpp>
#include <SushiSYCL/oneapi_graph/command_graph.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

static_assert(!std::is_default_constructible_v<experimental::node>);
static_assert(std::is_copy_constructible_v<experimental::node> &&
              std::is_copy_assignable_v<experimental::node>);
static_assert(!std::is_constructible_v<experimental::node, sycl::event>,
              "A program gets its nodes from a graph.");

TEST(Medium_Node, EqualsItsCopiesAlone)
{
    experimental::command_graph graph{sycl::queue(sycl::cpu_selector_v)};
    const experimental::node first = graph.add();
    const experimental::node second = graph.add();
    const std::optional<experimental::node> copy = first;
    EXPECT_EQ(*copy, first);
    EXPECT_NE(first, second);
    EXPECT_EQ(std::hash<experimental::node>()(*copy), std::hash<experimental::node>()(first));
}

TEST(Medium_Node, NamesTheCommandOfItsEvent)
{
    experimental::command_graph graph{sycl::queue(sycl::cpu_selector_v)};
    static_cast<void>(graph.add());
    const experimental::node second = graph.add();
    using namespace SushiSYCL::Api;
    const EventTicket ticket = EventAccess::reference_of(NodeAccess::event_of(second)).ticket;
    EXPECT_TRUE(is_recorded(ticket));
    EXPECT_EQ(node_of(ticket), 1U);
}

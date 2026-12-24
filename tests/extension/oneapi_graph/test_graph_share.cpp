/**************************************************************************/
/* test_graph_share.cpp                                                   */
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
 * @file test_graph_share.cpp
 * @brief Tests that the shares of a program keep the library's graphs.
 * @author Mustafa Garip
 * @see tests/extension/oneapi_graph/README.md
 */

#include <SushiSYCL/oneapi_graph/graph_share.hpp>

#include <gtest/gtest.h>

#include <utility>

#include <SushiSYCL/oneapi_graph/command_graph.hpp>

namespace experimental = sycl::ext::oneapi::experimental;
using namespace SushiSYCL::Api;
using SushiSYCL::Status;

TEST(Medium_GraphShare, KeepsAGraphAfterTheObjectThatMadeIt)
{
    const sycl::queue queue(sycl::cpu_selector_v);
    const QueueShare nodes = queue_for_nodes(queue.get_context(), queue.get_device());
    SharedGraph* graph = nullptr;
    ASSERT_EQ(create_graph(*nodes.get(), graph), Status::Ok);
    GraphShare first(graph);
    const GraphShare second = first;
    first = GraphShare();
    SharedExecutable* executable = nullptr;
    ASSERT_EQ(finalize_graph(*second.get(), false, executable), Status::Ok);
    ExecutableShare launched(executable);
    const ExecutableShare kept = launched;
    launched = ExecutableShare();
    EXPECT_EQ(update_executable(*kept.get(), *second.get()), Status::GraphMisuse);
}

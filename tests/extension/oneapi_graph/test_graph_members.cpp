/**************************************************************************/
/* test_graph_members.cpp                                                 */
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
 * @file test_graph_members.cpp
 * @brief Tests every way to launch a graph.
 * @author Mustafa Garip
 * @see tests/extension/oneapi_graph/README.md
 */

#include <SushiSYCL/oneapi_graph/graph_members.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace experimental = sycl::ext::oneapi::experimental;
using experimental::command_graph;
using experimental::graph_state;

/// @brief Holds a graph that copies one number over another.
class Medium_GraphMembers : public ::testing::Test
{
    protected:
        /// @brief Returns the graph, ready to launch.
        command_graph<graph_state::executable> copy_graph()
        {
            command_graph graph{queue_};
            graph.add(
                [this](sycl::handler& group)
                {
                    group.memcpy(&copy_, &number_, sizeof(number_));
                });
            return graph.finalize();
        }

        /// @brief Sets the source to @p number with a command.
        sycl::event write(int number)
        {
            return queue_.fill(&number_, number, 1);
        }

        sycl::queue queue_{sycl::cpu_selector_v};
        int number_ = 1;
        int copy_ = 0;
};

TEST_F(Medium_GraphMembers, LaunchFromAQueue)
{
    auto graph = copy_graph();
    queue_.ext_oneapi_graph(graph).wait();
    EXPECT_EQ(copy_, 1);
}

TEST_F(Medium_GraphMembers, LaunchBehindEvents)
{
    auto graph = copy_graph();
    queue_.ext_oneapi_graph(graph, write(2)).wait();
    EXPECT_EQ(copy_, 2);
    const std::vector<sycl::event> earlier{write(3)};
    queue_.ext_oneapi_graph(graph, earlier).wait();
    EXPECT_EQ(copy_, 3);
}

TEST_F(Medium_GraphMembers, LaunchWithoutAnEvent)
{
    auto graph = copy_graph();
    experimental::execute_graph(queue_, graph);
    queue_.wait();
    EXPECT_EQ(copy_, 1);
}

TEST_F(Medium_GraphMembers, LaunchFromACommandGroup)
{
    auto graph = copy_graph();
    const sycl::event written = write(4);
    queue_
        .submit(
            [&](sycl::handler& group)
            {
                group.depends_on(written);
                experimental::execute_graph(group, graph);
            })
        .wait();
    EXPECT_EQ(copy_, 4);
}

TEST_F(Medium_GraphMembers, RunOneLaunchAfterTheOther)
{
    command_graph recorded{queue_};
    const experimental::node sum = recorded.add(
        [this](sycl::handler& group)
        {
            group.memcpy(&copy_, &number_, sizeof(number_));
        });
    recorded.add(
        [this](sycl::handler& group)
        {
            group.memcpy(&number_, &copy_, sizeof(number_));
        },
        {experimental::property::node::depends_on(sum)});
    auto graph = recorded.finalize();
    sycl::queue other(sycl::cpu_selector_v);
    for (int round = 0; round < 50; ++round)
    {
        queue_.ext_oneapi_graph(graph);
        other.ext_oneapi_graph(graph);
    }
    queue_.wait();
    other.wait();
    EXPECT_EQ(copy_, 1);
    EXPECT_EQ(number_, 1);
}

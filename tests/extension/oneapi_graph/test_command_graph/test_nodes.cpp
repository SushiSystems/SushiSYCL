/**************************************************************************/
/* test_nodes.cpp                                                         */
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
 * @file test_nodes.cpp
 * @brief Tests graphs a program builds node by node.
 * @author Mustafa Garip
 * @see tests/extension/oneapi_graph/README.md
 */

#include <SushiSYCL/oneapi_graph/command_graph.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include <SushiSYCL/oneapi_graph/graph_members.hpp>

#include "extension/thrown_code.hpp"
#include "language_mode.hpp"
#include "shared_vector.hpp"

namespace experimental = sycl::ext::oneapi::experimental;
using experimental::command_graph;
using experimental::graph_state;
using experimental::property::graph::updatable;
using experimental::property::node::depends_on;

namespace
{
    constexpr std::size_t K_COUNT = 64;

    /// @brief Returns a command group that adds @p step to each of `K_COUNT` numbers.
    auto add_to(int* numbers, int step)
    {
        return [numbers, step](sycl::handler& group)
        {
            group.parallel_for(sycl::range<1>(K_COUNT),
                               [numbers, step](sycl::id<1> place)
                               {
                                   numbers[place] += step;
                               });
        };
    }

    /// @brief Returns a command group that doubles each of `K_COUNT` numbers.
    auto double_all(int* numbers)
    {
        return [numbers](sycl::handler& group)
        {
            group.parallel_for(sycl::range<1>(K_COUNT),
                               [numbers](sycl::id<1> place)
                               {
                                   numbers[place] *= 2;
                               });
        };
    }
} // namespace

TEST(Medium_CommandGraphNodes, SY_IN_MODE(RunBehindTheNodesTheyDependOn))
{
    sycl::queue queue;
    SharedVector<int> numbers = shared_vector(queue, K_COUNT, 1);
    command_graph graph{queue.get_context(), queue.get_device()};
    const experimental::node first = graph.add(add_to(numbers.data(), 2));
    graph.add(double_all(numbers.data()), {depends_on(first)});
    EXPECT_EQ(numbers.front(), 1) << "Nothing runs before a launch.";
    auto executable = graph.finalize();
    queue.ext_oneapi_graph(executable).wait();
    EXPECT_EQ(on_host(numbers), std::vector<int>(K_COUNT, 6));
    queue.ext_oneapi_graph(executable).wait();
    EXPECT_EQ(on_host(numbers), std::vector<int>(K_COUNT, 16));
}

TEST(Medium_CommandGraphNodes, SY_IN_MODE(MayHaveNoWork))
{
    sycl::queue queue;
    SharedVector<int> numbers = shared_vector(queue, K_COUNT, 1);
    command_graph graph{queue};
    const experimental::node first = graph.add(add_to(numbers.data(), 2));
    const experimental::node joined = graph.add({depends_on(std::vector{first})});
    graph.add(double_all(numbers.data()), {depends_on(joined)});
    auto executable = graph.finalize();
    queue.ext_oneapi_graph(executable).wait();
    EXPECT_EQ(on_host(numbers), std::vector<int>(K_COUNT, 6));
}

TEST(Medium_CommandGraphNodes, SY_IN_MODE(StayOutOfAnExecutableMadeBefore))
{
    sycl::queue queue;
    SharedVector<int> numbers = shared_vector(queue, K_COUNT, 1);
    command_graph graph{queue};
    const experimental::node first = graph.add(add_to(numbers.data(), 1));
    auto executable = graph.finalize();
    graph.add(double_all(numbers.data()), {depends_on(first)});
    queue.ext_oneapi_graph(executable).wait();
    EXPECT_EQ(on_host(numbers), std::vector<int>(K_COUNT, 2));
}

TEST(Medium_CommandGraphNodes, SY_IN_MODE(TakeOtherArgumentsInAnUpdate))
{
    sycl::queue queue;
    SharedVector<int> numbers = shared_vector(queue, K_COUNT, 1);
    SharedVector<int> others = shared_vector(queue, K_COUNT, 10);
    command_graph graph{queue};
    graph.add(add_to(numbers.data(), 1));
    command_graph next{queue};
    next.add(add_to(others.data(), 5));
    auto executable = graph.finalize({updatable{}});
    queue.ext_oneapi_graph(executable);
    executable.update(next);
    queue.ext_oneapi_graph(executable).wait();
    EXPECT_EQ(on_host(numbers), std::vector<int>(K_COUNT, 2));
    EXPECT_EQ(on_host(others), std::vector<int>(K_COUNT, 15));
}

TEST(Medium_CommandGraphNodes, SY_IN_MODE(StayWhenAnUpdateIsRefused))
{
    sycl::queue queue;
    SharedVector<int> numbers = shared_vector(queue, K_COUNT, 1);
    command_graph graph{queue};
    const experimental::node first = graph.add(add_to(numbers.data(), 1));
    auto fixed = graph.finalize();
    auto executable = graph.finalize({updatable{}});
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      fixed.update(graph);
                  }),
              sycl::errc::invalid);
    graph.add(double_all(numbers.data()), {depends_on(first)});
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      executable.update(graph);
                  }),
              sycl::errc::invalid);
    queue.ext_oneapi_graph(executable).wait();
    EXPECT_EQ(on_host(numbers), std::vector<int>(K_COUNT, 2));
}

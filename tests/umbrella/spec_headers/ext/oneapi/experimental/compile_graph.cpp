/**************************************************************************/
/* compile_graph.cpp                                                      */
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
 * @file compile_graph.cpp
 * @brief Checks that the path of the graph extension declares its names, as SushiRuntime uses them.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/ext/oneapi/experimental/graph.hpp>

#include <optional>
#include <vector>

#include <sycl/sycl.hpp>

namespace experimental = sycl::ext::oneapi::experimental;
using Modifiable = experimental::command_graph<experimental::graph_state::modifiable>;
using Executable = experimental::command_graph<experimental::graph_state::executable>;

/// @brief Builds, records, updates and launches a graph with each function a runtime calls.
sycl::event use_every_function(sycl::queue& queue, int* numbers)
{
    Modifiable graph(queue.get_context(), queue.get_device());
    const auto fill = [numbers](sycl::handler& group)
    {
        group.fill(numbers, 1, 16);
    };
    std::vector<experimental::node> nodes{graph.add(fill)};
    nodes.push_back(graph.add(fill, {experimental::property::node::depends_on(nodes)}));
    const std::optional<experimental::node> join =
        graph.add({experimental::property::node::depends_on(nodes)});
    nodes.push_back(*join);
    graph.begin_recording(queue);
    graph.end_recording(queue);
    std::optional<Executable> executable =
        graph.finalize({experimental::property::graph::updatable{}});
    executable->update(graph);
    experimental::execute_graph(queue, *executable);
    return queue.get_device().has(sycl::aspect::ext_oneapi_graph)
               ? queue.ext_oneapi_graph(*executable)
               : sycl::event();
}

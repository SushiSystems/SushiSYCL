/**************************************************************************/
/* node_graph.cpp                                                         */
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
 * @file node_graph.cpp
 * @brief Implements NodeGraph and the building of NodeGraphCalls.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "node_graph.hpp"

#include <algorithm>
#include <cstddef>
#include <new>

namespace SushiSYCL::GpuBackend
{
    Result<std::unique_ptr<BuiltGraph>> NodeGraph::build(NodeGraphCalls& calls,
                                                         const DriverGraph& graph)
    {
        const Result<GraphHandle> created = calls.create_graph();
        if (!created)
        {
            return created.status();
        }
        std::unique_ptr<NodeGraph> built(new (std::nothrow) NodeGraph(calls, created.value()));
        if (built == nullptr)
        {
            calls.destroy_graph(created.value());
            return Status::OutOfHostMemory;
        }
        if (const Status filled = built->fill(graph); filled != Status::Ok)
        {
            return filled;
        }
        return std::unique_ptr<BuiltGraph>(std::move(built));
    }

    NodeGraph::NodeGraph(NodeGraphCalls& calls, GraphHandle graph) noexcept
        : calls_(calls), graph_(graph)
    {
    }

    NodeGraph::~NodeGraph()
    {
        if (launch_ != GraphLaunchHandle{})
        {
            calls_.destroy_launch(launch_);
        }
        calls_.destroy_graph(graph_);
    }

    Status NodeGraph::launch(StreamHandle stream)
    {
        return calls_.launch(launch_, stream);
    }

    Status NodeGraph::update(const DriverGraph& now, const DriverGraph& next)
    {
        if (!can_replace_all(now, next))
        {
            return Status::Unsupported;
        }
        for (std::size_t place = 0; place < nodes_.size(); ++place)
        {
            const DriverCommand& command = next.nodes[place].command;
            const Status replaced = command == now.nodes[place].command
                                        ? Status::Ok
                                        : calls_.replace(launch_, nodes_[place], command);
            if (replaced != Status::Ok)
            {
                // Some nodes have changed, so this must not read as a graph left as it was.
                return replaced == Status::Unsupported ? Status::BackendFailure : replaced;
            }
        }
        return Status::Ok;
    }

    Status NodeGraph::fill(const DriverGraph& graph)
    {
        nodes_.reserve(graph.nodes.size());
        std::vector<NodeHandle> earlier;
        for (const DriverNode& node : graph.nodes)
        {
            earlier.clear();
            std::ranges::transform(graph.earlier_than(node), std::back_inserter(earlier),
                                   [this](std::uint32_t place)
                                   {
                                       return nodes_[place];
                                   });
            const Result<NodeHandle> added = calls_.add_node(graph_, node.command, earlier);
            if (!added)
            {
                return added.status();
            }
            nodes_.push_back(added.value());
        }
        const Result<GraphLaunchHandle> prepared = calls_.prepare(graph_);
        launch_ = prepared ? prepared.value() : GraphLaunchHandle{};
        return prepared.status();
    }

    bool NodeGraph::can_replace_all(const DriverGraph& now, const DriverGraph& next)
    {
        return std::ranges::equal(now.nodes, next.nodes,
                                  [this](const DriverNode& old, const DriverNode& young)
                                  {
                                      return old.command == young.command ||
                                             (old.command.index() == young.command.index() &&
                                              calls_.can_replace(old.command, young.command));
                                  });
    }
} // namespace SushiSYCL::GpuBackend

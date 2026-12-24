/**************************************************************************/
/* graph.cpp                                                              */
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
 * @file graph.cpp
 * @brief Implements Graph.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#include <SushiSYCL/graph/graph.hpp>

#include <algorithm>
#include <utility>

namespace SushiSYCL::Runtime
{
    NodeIndex Graph::add(NodeCommand command, std::span<const NodeIndex> earlier)
    {
        const auto index = static_cast<NodeIndex>(nodes_.size());
        const auto first = static_cast<std::uint32_t>(edges_.size());
        nodes_.push_back({std::move(command), first, 0});
        edges_.insert(edges_.end(), earlier.begin(), earlier.end());
        nodes_.back().earlier_count = static_cast<std::uint32_t>(earlier.size());
        return index;
    }

    std::span<const GraphNode> Graph::nodes() const noexcept
    {
        return nodes_;
    }

    std::span<const NodeIndex> Graph::earlier_than(const GraphNode& node) const noexcept
    {
        return std::span(edges_).subspan(node.first_earlier, node.earlier_count);
    }

    void Graph::cut_to(std::size_t count) noexcept
    {
        if (count < nodes_.size())
        {
            const auto first_edge = static_cast<std::ptrdiff_t>(nodes_[count].first_earlier);
            edges_.erase(edges_.begin() + first_edge, edges_.end());
            nodes_.erase(nodes_.begin() + static_cast<std::ptrdiff_t>(count), nodes_.end());
        }
    }

    void Graph::replace_launch(NodeIndex node, std::shared_ptr<const HeldLaunch> launch)
    {
        nodes_[node].command = KernelNode{std::move(launch), {}};
    }

    bool Graph::has_topology_of(const Graph& other) const noexcept
    {
        return std::ranges::equal(nodes_, other.nodes_,
                                  [](const GraphNode& mine, const GraphNode& theirs)
                                  {
                                      return mine.command.index() == theirs.command.index() &&
                                             mine.earlier_count == theirs.earlier_count;
                                  }) &&
               edges_ == other.edges_;
    }
} // namespace SushiSYCL::Runtime

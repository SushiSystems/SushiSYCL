/**************************************************************************/
/* graph.hpp                                                              */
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
 * @file graph.hpp
 * @brief Declares Graph, commands of one device and the order they need.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <span>
#include <vector>

#include <SushiSYCL/graph/graph_node.hpp>
#include <SushiSYCL/submission/held_launch.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Holds commands of one device, each behind earlier ones it names.
     *
     * The order they were added in is therefore one they can run in. A copy of a graph shares the
     * kernel objects, which no graph changes.
     */
    class Graph final
    {
        public:
            /// @brief Adds a node with @p command behind the nodes @p earlier.
            /// @pre @p earlier names nodes of the graph, each once.
            NodeIndex add(NodeCommand command, std::span<const NodeIndex> earlier);

            /// @brief Returns the nodes in the order they were added.
            [[nodiscard]] std::span<const GraphNode> nodes() const noexcept;

            /// @brief Returns the nodes that @p node, one of this graph, waits for.
            [[nodiscard]] std::span<const NodeIndex>
            earlier_than(const GraphNode& node) const noexcept;

            /// @brief Forgets every node but the first @p count.
            void cut_to(std::size_t count) noexcept;

            /// @brief Lets the kernel node @p node launch @p launch instead, which needs no more
            /// memory.
            /// @pre The node has a kernel.
            void replace_launch(NodeIndex node, std::shared_ptr<const HeldLaunch> launch);

            /// @brief Returns whether the nodes of both graphs have the same kinds and wait for the
            /// same nodes.
            [[nodiscard]] bool has_topology_of(const Graph& other) const noexcept;

        private:
            std::vector<GraphNode> nodes_;
            std::vector<NodeIndex> edges_;
    };
} // namespace SushiSYCL::Runtime

/**************************************************************************/
/* node_graph.hpp                                                         */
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
 * @file node_graph.hpp
 * @brief Declares NodeGraph, a graph the driver took node by node.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <memory>
#include <vector>

#include <SushiSYCL/gpu_driver/node_graph_calls.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Owns a graph of the driver, the names of its nodes and what is launched.
    class NodeGraph final : public BuiltGraph
    {
        public:
            /// @brief Builds @p graph with @p calls, which outlive the result.
            [[nodiscard]] static Result<std::unique_ptr<BuiltGraph>>
            build(NodeGraphCalls& calls, const DriverGraph& graph);

            NodeGraph(const NodeGraph&) = delete;
            NodeGraph& operator=(const NodeGraph&) = delete;
            NodeGraph(NodeGraph&&) = delete;
            NodeGraph& operator=(NodeGraph&&) = delete;
            ~NodeGraph() override;

            Status launch(StreamHandle stream) override;
            [[nodiscard]] Runtime::UpdateOutcome update(const DriverGraph& now,
                                                        const DriverGraph& next) override;

        private:
            /// @brief Takes over @p graph, which has no nodes.
            NodeGraph(NodeGraphCalls& calls, GraphHandle graph) noexcept;

            /// @brief Adds the nodes of @p graph and prepares the launch.
            Status fill(const DriverGraph& graph);

            /// @brief Returns whether the driver can put every node of @p next where that of @p now
            /// is.
            [[nodiscard]] bool can_replace_all(const DriverGraph& now, const DriverGraph& next);

            NodeGraphCalls& calls_;
            GraphHandle graph_;
            GraphLaunchHandle launch_{};
            std::vector<NodeHandle> nodes_;
    };
} // namespace SushiSYCL::GpuBackend

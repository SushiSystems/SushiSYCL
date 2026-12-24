/**************************************************************************/
/* node_graph_calls.hpp                                                   */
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
 * @file node_graph_calls.hpp
 * @brief Declares NodeGraphCalls, for a driver that takes a graph node by node.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <memory>
#include <span>

#include <SushiSYCL/gpu_driver/driver_graph.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/graph_calls.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /**
     * @brief Builds graphs in the way CUDA and HIP share: nodes go into a graph, which is turned into
     *        a launch once and then given to streams.
     *
     * It outlives the graphs it builds.
     */
    class NodeGraphCalls : public GraphCalls
    {
        public:
            [[nodiscard]] Result<std::unique_ptr<BuiltGraph>> build(const DriverGraph& graph) final;

            /// @brief Creates a graph without nodes.
            [[nodiscard]] virtual Result<GraphHandle> create_graph() = 0;

            /// @brief Destroys @p graph and the names of its nodes.
            virtual void destroy_graph(GraphHandle graph) noexcept = 0;

            /// @brief Adds a node with @p command to @p graph behind the nodes @p earlier; the kernel
            /// object is copied.
            [[nodiscard]] virtual Result<NodeHandle>
            add_node(GraphHandle graph, const DriverCommand& command,
                     std::span<const NodeHandle> earlier) = 0;

            /// @brief Turns @p graph into what a stream takes.
            [[nodiscard]] virtual Result<GraphLaunchHandle> prepare(GraphHandle graph) = 0;

            /// @brief Destroys @p launch, once those given have ended.
            virtual void destroy_launch(GraphLaunchHandle launch) noexcept = 0;

            /// @brief Returns whether `replace` can put @p next where @p now is; the two differ and
            /// are of one kind.
            [[nodiscard]] virtual bool can_replace(const DriverCommand& now,
                                                   const DriverCommand& next) = 0;

            /// @brief Lets the node @p node do @p command in the launches of @p launch that follow.
            /// @pre The graph the node was added to still exists.
            virtual Status replace(GraphLaunchHandle launch, NodeHandle node,
                                   const DriverCommand& command) = 0;

            /// @brief Gives @p launch to @p stream, where it starts only after it has ended before.
            virtual Status launch(GraphLaunchHandle launch, StreamHandle stream) = 0;
    };
} // namespace SushiSYCL::GpuBackend

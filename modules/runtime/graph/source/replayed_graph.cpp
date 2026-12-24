/**************************************************************************/
/* replayed_graph.cpp                                                     */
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
 * @file replayed_graph.cpp
 * @brief Implements ReplayedGraph.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#include <SushiSYCL/graph/replayed_graph.hpp>

#include <variant>

#include <SushiSYCL/submission/command.hpp>

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Gives the command of a node to a stream.
        struct Give
        {
                Stream& stream; /**< Gets the command. */

                Status operator()(const EmptyNode& /*node*/) const
                {
                    return Status::Ok;
                }

                Status operator()(const KernelNode& node) const
                {
                    return node.launch->run(stream);
                }

                template <Command Held>
                Status operator()(const Held& command) const
                {
                    return command.run(stream);
                }
        };
    } // namespace

    ReplayedGraph::ReplayedGraph(const Graph& graph) noexcept : graph_(&graph)
    {
    }

    Status ReplayedGraph::launch(Stream& stream)
    {
        for (const GraphNode& node : graph_->nodes())
        {
            const Status given = std::visit(Give{stream}, node.command);
            if (given != Status::Ok)
            {
                return given;
            }
        }
        return Status::Ok;
    }

    Result<UpdateOutcome> ReplayedGraph::update(const Graph& graph)
    {
        graph_ = &graph;
        return UpdateOutcome::Taken;
    }
} // namespace SushiSYCL::Runtime

/**************************************************************************/
/* lowered_graph.cpp                                                      */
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
 * @file lowered_graph.cpp
 * @brief Writes the nodes of a graph as commands of a driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "lowered_graph.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>
#include <variant>
#include <vector>

#include "split_commands.hpp"

namespace SushiSYCL::GpuBackend
{
    namespace
    {
        /// @brief Adds the commands it gets to a graph, those of one node one behind the other.
        class NodeWriter final : public CommandCalls
        {
            public:
                /// @brief Writes for a device with @p limits.
                explicit NodeWriter(const Runtime::GridLimits& limits) noexcept : limits_(limits)
                {
                }

                /// @brief Lets the next node wait for the nodes at @p earlier.
                void begin(std::vector<std::uint32_t> earlier) noexcept
                {
                    earlier_ = std::move(earlier);
                    has_command_ = false;
                }

                /// @brief Returns the place of the last node, after adding one without work if the
                /// commands were none.
                std::uint32_t end()
                {
                    if (!has_command_)
                    {
                        add(std::monostate{});
                    }
                    return earlier_.front();
                }

                /// @brief Returns the graph.
                [[nodiscard]] DriverGraph take() noexcept
                {
                    return std::move(graph_);
                }

                [[nodiscard]] Runtime::GridLimits grid_limits() const noexcept override
                {
                    return limits_;
                }

                Status launch(StreamHandle /*stream*/, const GridLaunch& launch) override
                {
                    add(launch);
                    return Status::Ok;
                }

                Status copy(StreamHandle /*stream*/, void* destination, const void* source,
                            std::size_t size) override
                {
                    add(ByteCopy{destination, source, size});
                    return Status::Ok;
                }

                Status copy_rows(StreamHandle /*stream*/, const RowCopy& rows) override
                {
                    add(rows);
                    return Status::Ok;
                }

                Status set(StreamHandle /*stream*/, void* destination, Runtime::SetPattern pattern,
                           std::size_t count) override
                {
                    add(ByteSet{destination, pattern, count});
                    return Status::Ok;
                }

            private:
                /// @brief Adds a node, for which the next command waits.
                void add(DriverCommand command)
                {
                    const auto place = static_cast<std::uint32_t>(graph_.nodes.size());
                    graph_.nodes.push_back({std::move(command),
                                            static_cast<std::uint32_t>(graph_.edges.size()),
                                            static_cast<std::uint32_t>(earlier_.size())});
                    std::ranges::copy(earlier_, std::back_inserter(graph_.edges));
                    earlier_.assign(1, place);
                    has_command_ = true;
                }

                Runtime::GridLimits limits_;
                DriverGraph graph_;
                std::vector<std::uint32_t> earlier_;
                bool has_command_ = false;
        };

        /// @brief Gives the command of a node to a writer.
        struct Split
        {
                SplitCommands& commands; /**< Splits the command. */

                Status operator()(const Runtime::EmptyNode& /*node*/) const
                {
                    return Status::Ok;
                }

                Status operator()(const Runtime::KernelNode& node) const
                {
                    return commands.launch(node.launch->launch());
                }

                Status operator()(const Runtime::CopyCommand& node) const
                {
                    return commands.copy(node.destination, node.source, node.size);
                }

                Status operator()(const Runtime::HeldStridedCopy& node) const
                {
                    return commands.copy_strided(node.copy);
                }

                Status operator()(const Runtime::SetCommand& node) const
                {
                    return commands.set(node.destination, node.pattern, node.count);
                }
        };
    } // namespace

    Result<DriverGraph> lowered_graph(const Runtime::Graph& graph,
                                      const Runtime::GridLimits& limits)
    {
        NodeWriter writer(limits);
        SplitCommands commands(writer, StreamHandle{});
        // A node may have become several, of which the last one ends it.
        std::vector<std::uint32_t> ends;
        ends.reserve(graph.nodes().size());
        for (const Runtime::GraphNode& node : graph.nodes())
        {
            std::vector<std::uint32_t> earlier;
            std::ranges::transform(graph.earlier_than(node), std::back_inserter(earlier),
                                   [&ends](Runtime::NodeIndex index)
                                   {
                                       return ends[index];
                                   });
            writer.begin(std::move(earlier));
            if (const Status written = std::visit(Split{commands}, node.command);
                written != Status::Ok)
            {
                return written;
            }
            ends.push_back(writer.end());
        }
        return writer.take();
    }
} // namespace SushiSYCL::GpuBackend

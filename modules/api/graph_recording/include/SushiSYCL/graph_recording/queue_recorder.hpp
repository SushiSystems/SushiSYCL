/**************************************************************************/
/* queue_recorder.hpp                                                     */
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
 * @file queue_recorder.hpp
 * @brief Declares QueueRecorder, which puts the commands of a queue into a graph.
 * @author Mustafa Garip
 * @see modules/api/graph_recording/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/event_tickets/recorded_ticket.hpp>
#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/graph/graph_stream.hpp>
#include <SushiSYCL/graph_recording/open_graph.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says what a recorded command waits for beside the commands it names.
    enum class RecordedOrder : std::uint8_t
    {
        Chain,    /**< The one before, as in an in-order queue. */
        Free,     /**< The last barrier, as in an out-of-order queue. */
        Explicit, /**< Nothing, as in a graph the program builds node by node. */
    };

    /**
     * @brief Adds the commands of one queue to a graph; any thread may call it.
     *
     * A recorded command may wait for commands of the same graph alone, and is named by a ticket
     * that means nothing outside of it.
     */
    class QueueRecorder final
    {
        public:
            /// @brief Adds to @p graph in the order @p order.
            QueueRecorder(std::shared_ptr<OpenGraph> graph, RecordedOrder order) noexcept;

            QueueRecorder(const QueueRecorder&) = delete;
            QueueRecorder& operator=(const QueueRecorder&) = delete;
            QueueRecorder(QueueRecorder&&) = delete;
            QueueRecorder& operator=(QueueRecorder&&) = delete;
            ~QueueRecorder() = default;

            /// @brief Returns whether it adds to @p graph.
            [[nodiscard]] bool adds_to(const OpenGraph& graph) const noexcept;

            /**
             * @brief Adds what @p give issues in the stream it gets, behind @p dependencies.
             *
             * After a failure the graph is as it was.
             *
             * @param ticket Gets the name of the last node.
             * @return `Status::GraphMisuse` for a dependency that is no node of the graph.
             */
            template <typename Give>
            [[nodiscard]] Status record(const Give& give, const Dependencies& dependencies,
                                        EventTicket& ticket)
            {
                return graph_->change(
                    [&](Runtime::Graph& graph)
                    {
                        Result<Nodes> earlier = nodes_before(dependencies);
                        if (!earlier)
                        {
                            return earlier.status();
                        }
                        const std::size_t count = graph.nodes().size();
                        Runtime::GraphStream stream(graph, earlier.value());
                        const Status given = give(stream);
                        const Result<Runtime::NodeIndex> last =
                            given == Status::Ok ? stream.finish() : given;
                        if (!last)
                        {
                            graph.cut_to(count);
                            return last.status();
                        }
                        note(last.value(), earlier.value());
                        ticket = recorded_ticket(graph_->number(), last.value());
                        return Status::Ok;
                    });
            }

            /**
             * @brief Adds an empty node behind @p dependencies and, if @p is_behind_all, behind every
             *        command of the queue; the commands that follow wait for it.
             *
             * @return `Status::GraphMisuse` in a graph that is built node by node.
             */
            [[nodiscard]] Status block(bool is_behind_all, const Dependencies& dependencies,
                                       EventTicket& ticket);

        private:
            using Nodes = std::vector<Runtime::NodeIndex>;

            /// @brief Returns the nodes a command behind @p dependencies waits for, each once.
            [[nodiscard]] Result<Nodes> nodes_before(const Dependencies& dependencies);

            /// @brief Notes that the queue has got the node @p node behind the nodes @p earlier.
            void note(Runtime::NodeIndex node, const Nodes& earlier) noexcept;

            std::shared_ptr<OpenGraph> graph_;
            RecordedOrder order_;
            std::optional<Runtime::NodeIndex> last_barrier_;
            Nodes unawaited_;
    };
} // namespace SushiSYCL::Api

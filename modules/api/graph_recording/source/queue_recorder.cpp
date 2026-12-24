/**************************************************************************/
/* queue_recorder.cpp                                                     */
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
 * @file queue_recorder.cpp
 * @brief Implements QueueRecorder.
 * @author Mustafa Garip
 * @see modules/api/graph_recording/README.md
 */

#include <SushiSYCL/graph_recording/queue_recorder.hpp>

#include <algorithm>
#include <span>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "graph_recording_log_category.hpp"

namespace SushiSYCL::Api
{
    QueueRecorder::QueueRecorder(std::shared_ptr<OpenGraph> graph, RecordedOrder order) noexcept
        : graph_(std::move(graph)), order_(order)
    {
    }

    bool QueueRecorder::adds_to(const OpenGraph& graph) const noexcept
    {
        return graph_.get() == &graph;
    }

    Status QueueRecorder::block(bool is_behind_all, const Dependencies& dependencies,
                                EventTicket& ticket)
    {
        if (order_ == RecordedOrder::Explicit)
        {
            SY_LOG_ERROR(
                K_GRAPH_RECORDING_LOG_CATEGORY,
                "a graph that is built node by node has no queue a barrier could hold; the "
                "barrier is refused");
            return Status::GraphMisuse;
        }
        return graph_->change(
            [&](Runtime::Graph& graph)
            {
                Result<Nodes> earlier = nodes_before(dependencies);
                if (!earlier)
                {
                    return earlier.status();
                }
                Nodes& nodes = earlier.value();
                if (is_behind_all)
                {
                    nodes.insert(nodes.end(), unawaited_.begin(), unawaited_.end());
                    std::ranges::sort(nodes);
                    nodes.erase(std::ranges::unique(nodes).begin(), nodes.end());
                }
                const Runtime::NodeIndex barrier = graph.add(Runtime::EmptyNode{}, nodes);
                note(barrier, nodes);
                last_barrier_ = barrier;
                ticket = recorded_ticket(graph_->number(), barrier);
                return Status::Ok;
            });
    }

    Result<QueueRecorder::Nodes> QueueRecorder::nodes_before(const Dependencies& dependencies)
    {
        // The note that follows a new node must not fail, so it gets its room first.
        unawaited_.reserve(unawaited_.size() + 1);
        Nodes nodes;
        nodes.reserve(dependencies.count + 1);
        for (const EventReference& event : std::span(dependencies.events, dependencies.count))
        {
            if (event.queue == nullptr)
            {
                continue;
            }
            if (!is_recorded_in(event.ticket, graph_->number()))
            {
                SY_LOG_ERROR(
                    K_GRAPH_RECORDING_LOG_CATEGORY,
                    "a command of a graph can only wait for commands of the same graph; it "
                    "is refused");
                return Status::GraphMisuse;
            }
            nodes.push_back(node_of(event.ticket));
        }
        if (last_barrier_)
        {
            nodes.push_back(*last_barrier_);
        }
        std::ranges::sort(nodes);
        nodes.erase(std::ranges::unique(nodes).begin(), nodes.end());
        return nodes;
    }

    void QueueRecorder::note(Runtime::NodeIndex node, const Nodes& earlier) noexcept
    {
        if (order_ == RecordedOrder::Chain)
        {
            last_barrier_ = node;
            return;
        }
        if (order_ == RecordedOrder::Free)
        {
            std::erase_if(unawaited_,
                          [&earlier](Runtime::NodeIndex waiting)
                          {
                              return std::ranges::binary_search(earlier, waiting);
                          });
            unawaited_.push_back(node);
        }
    }
} // namespace SushiSYCL::Api

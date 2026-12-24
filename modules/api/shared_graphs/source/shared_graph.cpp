/**************************************************************************/
/* shared_graph.cpp                                                       */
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
 * @file shared_graph.cpp
 * @brief Implements SharedGraph.
 * @author Mustafa Garip
 * @see modules/api/shared_graphs/README.md
 */

#include <SushiSYCL/shared_graphs/shared_graph.hpp>

#include <algorithm>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "shared_graphs_log_category.hpp"

namespace SushiSYCL::Api
{
    Result<SharedGraph*> SharedGraph::create(QueueShare nodes)
    {
        auto graph = std::make_shared<OpenGraph>();
        const Status started = nodes.get()->start_recording(
            std::make_shared<QueueRecorder>(graph, RecordedOrder::Explicit));
        if (started != Status::Ok)
        {
            return started;
        }
        return new SharedGraph(std::move(nodes), std::move(graph));
    }

    SharedGraph::SharedGraph(QueueShare nodes, std::shared_ptr<OpenGraph> graph) noexcept
        : nodes_(std::move(nodes)), graph_(std::move(graph))
    {
    }

    SharedGraph::~SharedGraph()
    {
        stop_recording();
    }

    void SharedGraph::retain() noexcept
    {
        shares_.fetch_add(1, std::memory_order_relaxed);
    }

    void SharedGraph::release() noexcept
    {
        if (shares_.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            delete this;
        }
    }

    SharedQueue& SharedGraph::nodes() const noexcept
    {
        return *nodes_.get();
    }

    Status SharedGraph::start_recording(SharedQueue& queue)
    {
        if (queue.device().context != nodes().device().context)
        {
            SY_LOG_ERROR(K_SHARED_GRAPHS_LOG_CATEGORY,
                         "a graph records queues of its own device and context alone; the queue is "
                         "refused");
            return Status::GraphMisuse;
        }
        const std::scoped_lock lock(mutex_);
        if (std::ranges::any_of(sessions_,
                                [&queue](const Session& session)
                                {
                                    return session.queue.get() == &queue;
                                }))
        {
            return Status::Ok;
        }
        sessions_.reserve(sessions_.size() + 1);
        std::shared_ptr<QueueRecorder> recorder = recorder_for(queue);
        const Status started = queue.start_recording(recorder);
        if (started == Status::Ok)
        {
            queue.retain();
            sessions_.push_back({QueueShare(&queue), std::move(recorder)});
        }
        return started;
    }

    Status SharedGraph::stop_recording(SharedQueue& queue)
    {
        const std::scoped_lock lock(mutex_);
        const auto session = std::ranges::find_if(sessions_,
                                                  [&queue](const Session& candidate)
                                                  {
                                                      return candidate.queue.get() == &queue;
                                                  });
        if (session != sessions_.end())
        {
            const Status stopped = queue.stop_recording(*session->recorder);
            sessions_.erase(session);
            return stopped;
        }
        if (queue.recorder() != nullptr)
        {
            SY_LOG_ERROR(
                K_SHARED_GRAPHS_LOG_CATEGORY,
                "the queue records into another graph, which alone can end it; the call is "
                "refused");
            return Status::GraphMisuse;
        }
        return Status::Ok;
    }

    void SharedGraph::stop_recording() noexcept
    {
        std::vector<Session> ended;
        {
            const std::scoped_lock lock(mutex_);
            ended.swap(sessions_);
        }
        for (const Session& session : ended)
        {
            // A session is the only one its queue has, so ending it cannot be refused.
            static_cast<void>(session.queue.get()->stop_recording(*session.recorder));
        }
    }

    Runtime::Graph SharedGraph::copy() const
    {
        return graph_->copy();
    }

    std::shared_ptr<QueueRecorder> SharedGraph::recorder_for(SharedQueue& queue)
    {
        std::shared_ptr<QueueRecorder> last = queue.last_recorder();
        if (last != nullptr && last->adds_to(*graph_))
        {
            return last;
        }
        return recorders_.emplace_back(std::make_shared<QueueRecorder>(
            graph_, queue.is_in_order() ? RecordedOrder::Chain : RecordedOrder::Free));
    }
} // namespace SushiSYCL::Api

/**************************************************************************/
/* shared_executable.cpp                                                  */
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
 * @file shared_executable.cpp
 * @brief Implements SharedExecutable.
 * @author Mustafa Garip
 * @see modules/api/shared_graphs/README.md
 */

#include <SushiSYCL/shared_graphs/shared_executable.hpp>

#include <span>
#include <utility>
#include <vector>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>

#include "shared_graphs_log_category.hpp"

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns whether a launch in @p queue starts behind @p last without being told.
        bool follows_by_itself(const SharedQueue& queue, const GivenCommand& last) noexcept
        {
            return last.queue.get() == nullptr ||
                   (last.queue.get() == &queue && queue.is_in_order());
        }

        /// @brief Logs why a call is refused.
        /// @return `Status::GraphMisuse`.
        Status refuse(const char* reason)
        {
            SY_LOG_ERROR(K_SHARED_GRAPHS_LOG_CATEGORY, "{}; the call is refused", reason);
            return Status::GraphMisuse;
        }
    } // namespace

    Result<SharedExecutable*> SharedExecutable::create(const QueueDevice& device,
                                                       Runtime::Graph graph, GraphUpdates updates,
                                                       RetiredObjects& retired)
    {
        Result<std::unique_ptr<LaunchedGraph>> launched =
            LaunchedGraph::build(device, std::move(graph), {});
        if (!launched)
        {
            return launched.status();
        }
        return new SharedExecutable(device, std::move(launched).value(), updates, retired);
    }

    SharedExecutable::SharedExecutable(const QueueDevice& device,
                                       std::unique_ptr<LaunchedGraph> launched,
                                       GraphUpdates updates, RetiredObjects& retired) noexcept
        : device_(device), updates_(updates), retired_(retired), launched_(std::move(launched))
    {
    }

    SharedExecutable::~SharedExecutable()
    {
        retired_.retire(std::move(launched_));
    }

    void SharedExecutable::retain() noexcept
    {
        shares_.fetch_add(1, std::memory_order_relaxed);
    }

    void SharedExecutable::release() noexcept
    {
        if (shares_.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            delete this;
        }
    }

    Status SharedExecutable::launch_on(SharedQueue& queue, const Dependencies& dependencies,
                                       EventTicket& ticket, const Issue& issue)
    {
        if (queue.device().context != device_.context)
        {
            return refuse("a graph runs in queues of its own device and context alone");
        }
        const std::scoped_lock lock(mutex_);
        if (launched_->is_broken())
        {
            return refuse("an update of the graph has failed half-way, so it cannot be launched");
        }
        const std::span<const EventReference> named(dependencies.events, dependencies.count);
        std::vector<EventReference> events(named.begin(), named.end());
        const GivenCommand& last = launched_->last();
        if (!follows_by_itself(queue, last))
        {
            events.push_back(last.name());
        }
        const Dependencies behind{events.data(), events.size(), dependencies.marks};
        const Status issued = issue(launched_->command(), behind, ticket);
        if (issued == Status::Ok)
        {
            launched_->note({keep(queue), ticket});
        }
        return issued;
    }

    Status SharedExecutable::update(const QueueDevice& device, Runtime::Graph graph)
    {
        if (updates_ == GraphUpdates::Refused)
        {
            return refuse(
                "a graph that was made without property::graph::updatable stays as it is");
        }
        if (device.context != device_.context)
        {
            return refuse("a graph takes commands of its own device and context alone");
        }
        const std::scoped_lock lock(mutex_);
        if (!graph.has_topology_of(launched_->graph()))
        {
            SY_LOG_ERROR(K_SHARED_GRAPHS_LOG_CATEGORY,
                         "an update has {} nodes and the graph {}, or their kinds or edges differ; "
                         "the update is refused",
                         graph.nodes().size(), launched_->graph().nodes().size());
            return Status::TopologyMismatch;
        }
        const Result<Runtime::UpdateOutcome> outcome = launched_->update(graph);
        if (!outcome || outcome.value() == Runtime::UpdateOutcome::Taken)
        {
            return outcome.status();
        }
        Result<std::unique_ptr<LaunchedGraph>> made =
            LaunchedGraph::build(device_, std::move(graph), launched_->last());
        if (!made)
        {
            return made.status();
        }
        retired_.retire(std::exchange(launched_, std::move(made).value()));
        return Status::Ok;
    }
} // namespace SushiSYCL::Api

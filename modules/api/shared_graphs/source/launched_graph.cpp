/**************************************************************************/
/* launched_graph.cpp                                                     */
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
 * @file launched_graph.cpp
 * @brief Implements LaunchedGraph.
 * @author Mustafa Garip
 * @see modules/api/shared_graphs/README.md
 */

#include <SushiSYCL/shared_graphs/launched_graph.hpp>

#include <algorithm>
#include <atomic>
#include <optional>
#include <utility>
#include <variant>

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns whether a kernel of @p graph borrows memory.
        bool borrows_memory(const Runtime::Graph& graph) noexcept
        {
            return std::ranges::any_of(
                graph.nodes(),
                [](const Runtime::GraphNode& node)
                {
                    const auto* const kernel = std::get_if<Runtime::KernelNode>(&node.command);
                    return kernel != nullptr && kernel->scratch.place != nullptr;
                });
        }
    } // namespace

    Result<std::unique_ptr<LaunchedGraph>>
    LaunchedGraph::build(const QueueDevice& device, Runtime::Graph graph, GivenCommand last)
    {
        Result<Runtime::GraphScratch> scratch =
            Runtime::GraphScratch::lend_to(graph, *device.context, *device.heap);
        if (!scratch)
        {
            return scratch.status();
        }
        auto kept = std::make_unique<const Runtime::Graph>(std::move(graph));
        Result<std::unique_ptr<Runtime::ExecutableGraph>> executable =
            Runtime::build_executable(*device.context, *kept);
        if (!executable)
        {
            return executable.status();
        }
        return std::unique_ptr<LaunchedGraph>(
            new LaunchedGraph(std::move(kept), std::move(scratch).value(),
                              std::move(executable).value(), std::move(last)));
    }

    LaunchedGraph::LaunchedGraph(std::unique_ptr<const Runtime::Graph> graph,
                                 Runtime::GraphScratch scratch,
                                 std::unique_ptr<Runtime::ExecutableGraph> executable,
                                 GivenCommand last) noexcept
        : graph_(std::move(graph)),
          scratch_(std::move(scratch)),
          executable_(std::move(executable)),
          last_(std::move(last))
    {
    }

    LaunchedGraph::~LaunchedGraph()
    {
        if (last_.queue.get() != nullptr)
        {
            // The queue keeps and logs what its commands failed with.
            static_cast<void>(last_.queue.get()->wait(last_.ticket));
        }
    }

    const Runtime::Graph& LaunchedGraph::graph() const noexcept
    {
        return *graph_;
    }

    bool LaunchedGraph::is_broken() const noexcept
    {
        return is_broken_;
    }

    Runtime::GraphLaunchCommand LaunchedGraph::command() const
    {
        return {executable_};
    }

    void LaunchedGraph::note(GivenCommand launch) noexcept
    {
        last_ = std::move(launch);
    }

    const GivenCommand& LaunchedGraph::last() const noexcept
    {
        return last_;
    }

    Result<Runtime::UpdateOutcome> LaunchedGraph::update(Runtime::Graph graph)
    {
        // Launches the device has not ended still use the borrowed memory.
        if (is_broken_ || is_held() || !scratch_.is_empty() || borrows_memory(graph))
        {
            return Runtime::UpdateOutcome::Untaken;
        }
        auto kept = std::make_unique<const Runtime::Graph>(std::move(graph));
        const Result<Runtime::UpdateOutcome> outcome = executable_->update(*kept);
        if (outcome && outcome.value() == Runtime::UpdateOutcome::Taken)
        {
            graph_ = std::move(kept);
        }
        is_broken_ = outcome && outcome.value() == Runtime::UpdateOutcome::Broken;
        return outcome;
    }

    DrainState LaunchedGraph::drain_state()
    {
        if (last_.queue.get() == nullptr)
        {
            return DrainState::Drained;
        }
        const Result<std::optional<Runtime::Mark>> end =
            last_.queue.get()->end_of(last_.ticket);
        return end && end.value() ? drain_state_of(*end.value()) : DrainState::Drained;
    }

    bool LaunchedGraph::is_held() const noexcept
    {
        if (executable_.use_count() > 1)
        {
            return true;
        }
        // The thread that let go of the last other share has given its launch before.
        std::atomic_thread_fence(std::memory_order_acquire);
        return false;
    }
} // namespace SushiSYCL::Api

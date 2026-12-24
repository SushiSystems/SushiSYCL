/**************************************************************************/
/* launched_graph.hpp                                                     */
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
 * @file launched_graph.hpp
 * @brief Declares LaunchedGraph, a graph in the form a device launches, and its last launch.
 * @author Mustafa Garip
 * @see modules/api/shared_graphs/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/graph/executable_graph.hpp>
#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/graph/graph_launch_command.hpp>
#include <SushiSYCL/graph/graph_scratch.hpp>
#include <SushiSYCL/shared_queue/drainable.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names a command of a queue and keeps the queue.
    struct GivenCommand
    {
            QueueShare queue;   /**< Holds the queue, or nothing when there is no command. */
            EventTicket ticket; /**< Names the command. */
    };

    /// @brief Owns a graph, what its kernels borrow and what the device launches; one thread at a
    /// time calls it.
    class LaunchedGraph final : public Drainable
    {
        public:
            /**
             * @brief Prepares @p graph for @p device, whose context and heap outlive the result.
             *
             * @param last Is the command the first launch has to wait for.
             */
            [[nodiscard]] static Result<std::unique_ptr<LaunchedGraph>>
            build(const QueueDevice& device, Runtime::Graph graph, GivenCommand last);

            LaunchedGraph(const LaunchedGraph&) = delete;
            LaunchedGraph& operator=(const LaunchedGraph&) = delete;
            LaunchedGraph(LaunchedGraph&&) = delete;
            LaunchedGraph& operator=(LaunchedGraph&&) = delete;

            /// @brief Waits for the last launch.
            ~LaunchedGraph() override;

            /// @brief Returns the graph it launches.
            [[nodiscard]] const Runtime::Graph& graph() const noexcept;

            /// @brief Returns whether an update failed half-way, so that no launch may follow.
            [[nodiscard]] bool is_broken() const noexcept;

            /// @brief Returns the command that launches the graph.
            [[nodiscard]] Runtime::GraphLaunchCommand command() const;

            /// @brief Notes that @p launch is the last one.
            void note(GivenCommand launch) noexcept;

            /// @brief Returns the last launch, or the command the first one has to wait for.
            [[nodiscard]] const GivenCommand& last() const noexcept;

            /**
             * @brief Takes the commands of @p graph, which has the same topology, for the launches
             *        that follow.
             *
             * @return `Status::Unsupported` when nothing has changed because only a new object can
             *         take them. Another failure breaks this one.
             */
            [[nodiscard]] Status update(Runtime::Graph graph);

            [[nodiscard]] DrainState drain_state() override;

        private:
            /// @brief Owns @p graph and @p scratch, which its kernels borrow.
            LaunchedGraph(std::unique_ptr<const Runtime::Graph> graph,
                          Runtime::GraphScratch scratch,
                          std::unique_ptr<Runtime::ExecutableGraph> executable,
                          GivenCommand last) noexcept;

            /// @brief Returns whether a queue still holds a launch no stream has got.
            [[nodiscard]] bool is_held() const noexcept;

            std::unique_ptr<const Runtime::Graph> graph_;
            Runtime::GraphScratch scratch_;
            std::shared_ptr<Runtime::ExecutableGraph> executable_;
            GivenCommand last_;
            bool is_broken_ = false;
    };
} // namespace SushiSYCL::Api

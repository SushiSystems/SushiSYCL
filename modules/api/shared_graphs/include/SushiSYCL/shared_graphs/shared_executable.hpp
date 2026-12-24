/**************************************************************************/
/* shared_executable.hpp                                                  */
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
 * @file shared_executable.hpp
 * @brief Declares SharedExecutable, the graph behind an executable `command_graph`.
 * @author Mustafa Garip
 * @see modules/api/shared_graphs/README.md
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/graph/graph_launch_command.hpp>
#include <SushiSYCL/shared_graphs/launched_graph.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    class RetiredObjects;

    /// @brief Says whether an executable graph can take other commands later.
    enum class GraphUpdates : std::uint8_t
    {
        Refused, /**< It keeps the commands it was made with. */
        Allowed, /**< It takes those of a graph with the same topology. */
    };

    /**
     * @brief Shares a graph that is ready to launch between the threads of a program.
     *
     * Any thread may call it. Each launch starts once the one before it has ended, in whatever queue
     * that was. Who creates it holds the first share; the last one to give its share back hands the
     * graph to the retired ones, which let its launches end.
     */
    class SharedExecutable final
    {
        public:
            /// @brief Gives the command to a queue behind the dependencies it gets, and notes its
            /// name.
            using Issue = std::function<Status(const Runtime::GraphLaunchCommand& command,
                                               const Dependencies& behind, EventTicket& ticket)>;

            /**
             * @brief Prepares @p graph for @p device.
             *
             * @param device The device, whose context and heap outlive the graph.
             * @param retired Takes over what the device may still use, and outlives the graph.
             */
            [[nodiscard]] static Result<SharedExecutable*> create(const QueueDevice& device,
                                                                  Runtime::Graph graph,
                                                                  GraphUpdates updates,
                                                                  RetiredObjects& retired);

            SharedExecutable(const SharedExecutable&) = delete;
            SharedExecutable& operator=(const SharedExecutable&) = delete;
            SharedExecutable(SharedExecutable&&) = delete;
            SharedExecutable& operator=(SharedExecutable&&) = delete;

            /// @brief Takes a share.
            void retain() noexcept;

            /// @brief Gives a share back.
            void release() noexcept;

            /**
             * @brief Lets @p issue give a launch to @p queue, behind @p dependencies and the launch
             *        before it.
             *
             * @return `Status::GraphMisuse` for a queue of another device, and after an update that
             *         failed half-way.
             */
            [[nodiscard]] Status launch_on(SharedQueue& queue, const Dependencies& dependencies,
                                           EventTicket& ticket, const Issue& issue);

            /**
             * @brief Takes the commands of @p graph, a graph of @p device, for the launches that
             *        follow; those given already keep theirs.
             *
             * @return `Status::GraphMisuse` when updates are refused or the device is another one,
             *         and `Status::TopologyMismatch` when the nodes or their order differ.
             */
            [[nodiscard]] Status update(const QueueDevice& device, Runtime::Graph graph);

        private:
            /// @brief Holds @p launched with one share.
            SharedExecutable(const QueueDevice& device, std::unique_ptr<LaunchedGraph> launched,
                             GraphUpdates updates, RetiredObjects& retired) noexcept;

            /// @brief Hands what it holds to the retired ones.
            ~SharedExecutable();

            std::atomic<std::uint32_t> shares_{1};
            const QueueDevice device_;
            const GraphUpdates updates_;
            RetiredObjects& retired_;
            std::mutex mutex_;
            std::unique_ptr<LaunchedGraph> launched_;
    };
} // namespace SushiSYCL::Api

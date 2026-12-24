/**************************************************************************/
/* shared_graph.hpp                                                       */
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
 * @file shared_graph.hpp
 * @brief Declares SharedGraph, the graph behind a modifiable `command_graph`.
 * @author Mustafa Garip
 * @see modules/api/shared_graphs/README.md
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/graph_recording/open_graph.hpp>
#include <SushiSYCL/graph_recording/queue_recorder.hpp>
#include <SushiSYCL/shared_queue/kept_queue.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Shares a graph that still gets nodes between the threads of a program.
     *
     * Any thread may call it. Nodes come from queues that record and from a queue of the graph's own,
     * whose commands wait for nothing but what they name. Who creates the graph holds the first
     * share; when the last one is given back, no queue records into it any more.
     */
    class SharedGraph final
    {
        public:
            /**
             * @brief Creates a graph without nodes.
             *
             * @param nodes Is a queue nobody else has, made to record only, and says which device the
             *        graph is for.
             */
            [[nodiscard]] static Result<SharedGraph*> create(KeptQueue nodes);

            SharedGraph(const SharedGraph&) = delete;
            SharedGraph& operator=(const SharedGraph&) = delete;
            SharedGraph(SharedGraph&&) = delete;
            SharedGraph& operator=(SharedGraph&&) = delete;

            /// @brief Takes a share.
            void retain() noexcept;

            /// @brief Gives a share back.
            void release() noexcept;

            /// @brief Returns the graph's own queue.
            [[nodiscard]] SharedQueue& nodes() const noexcept;

            /**
             * @brief Lets the graph get the commands of @p queue; one that records into it already
             *        goes on.
             *
             * An in-order queue that recorded into the graph before goes on behind its last node.
             * @return `Status::GraphMisuse` for a queue of another device and for one that records
             *         into another graph.
             */
            [[nodiscard]] Status start_recording(SharedQueue& queue);

            /// @brief Lets @p queue give its commands to the device again, if it does not already.
            /// @return `Status::GraphMisuse` for a queue that records into another graph.
            [[nodiscard]] Status stop_recording(SharedQueue& queue);

            /// @brief Lets every queue that records into the graph give its commands to the device
            /// again.
            void stop_recording() noexcept;

            /// @brief Returns the graph as it is now.
            [[nodiscard]] Runtime::Graph copy() const;

        private:
            /// @brief Is a queue that records into the graph.
            struct Session
            {
                    KeptQueue queue;                         /**< Keeps the queue. */
                    std::shared_ptr<QueueRecorder> recorder; /**< Gets its commands. */
            };

            /// @brief Holds @p graph, which gets the commands of @p nodes, with one share.
            SharedGraph(KeptQueue nodes, std::shared_ptr<OpenGraph> graph) noexcept;

            /// @brief Ends every recording.
            ~SharedGraph();

            /// @brief Returns the recorder @p queue had for this graph, or a new one.
            [[nodiscard]] std::shared_ptr<QueueRecorder> recorder_for(SharedQueue& queue);

            std::atomic<std::uint32_t> shares_{1};
            const KeptQueue nodes_;
            const std::shared_ptr<OpenGraph> graph_;
            mutable std::mutex mutex_;
            std::vector<std::shared_ptr<QueueRecorder>> recorders_;
            std::vector<Session> sessions_;
    };
} // namespace SushiSYCL::Api

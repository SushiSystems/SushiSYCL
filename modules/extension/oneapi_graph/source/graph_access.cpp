/**************************************************************************/
/* graph_access.cpp                                                       */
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
 * @file graph_access.cpp
 * @brief Implements the functions of the library for graphs.
 * @author Mustafa Garip
 * @see modules/extension/oneapi_graph/README.md
 */

#include <SushiSYCL/oneapi_graph/graph_access.hpp>

#include <utility>

#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/shared_graphs/shared_executable.hpp>
#include <SushiSYCL/shared_graphs/shared_graph.hpp>
#include <SushiSYCL/shared_queue/kept_queue.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns the place where the graphs of the process finish; it is never destroyed,
        /// as the runtime behind them is not.
        RetiredObjects& retired_graphs()
        {
            static RetiredObjects* const graphs = new RetiredObjects;
            return *graphs;
        }

        /// @brief Hands the object of @p made to @p place, or returns the failure.
        template <typename Object>
        Status hand_over(const Result<Object*>& made, Object*& place) noexcept
        {
            place = made ? made.value() : nullptr;
            return made.status();
        }
    } // namespace

    Status create_graph(SharedQueue& nodes, SharedGraph*& graph) noexcept
    {
        return at_boundary("a new graph",
                           [&]
                           {
                               nodes.retain();
                               return hand_over(SharedGraph::create(KeptQueue(&nodes)), graph);
                           });
    }

    void retain_graph(SharedGraph& graph) noexcept
    {
        graph.retain();
    }

    void release_graph(SharedGraph& graph) noexcept
    {
        graph.release();
    }

    Status start_recording(SharedGraph& graph, SharedQueue& queue) noexcept
    {
        return at_boundary("the recording of a queue",
                           [&]
                           {
                               return graph.start_recording(queue);
                           });
    }

    Status stop_recording(SharedGraph& graph, SharedQueue& queue) noexcept
    {
        return at_boundary("the end of a recording",
                           [&]
                           {
                               return graph.stop_recording(queue);
                           });
    }

    void stop_every_recording(SharedGraph& graph) noexcept
    {
        graph.stop_recording();
    }

    Status finalize_graph(const SharedGraph& graph, bool is_updatable,
                          SharedExecutable*& executable) noexcept
    {
        return at_boundary("the preparation of a graph",
                           [&]
                           {
                               retired_graphs().collect();
                               return hand_over(
                                   SharedExecutable::create(graph.nodes().device(), graph.copy(),
                                                            is_updatable ? GraphUpdates::Allowed
                                                                         : GraphUpdates::Refused,
                                                            retired_graphs()),
                                   executable);
                           });
    }

    void retain_executable(SharedExecutable& executable) noexcept
    {
        executable.retain();
    }

    void release_executable(SharedExecutable& executable) noexcept
    {
        executable.release();
    }

    Status update_executable(SharedExecutable& executable, const SharedGraph& graph) noexcept
    {
        return at_boundary("the update of a graph",
                           [&]
                           {
                               retired_graphs().collect();
                               return executable.update(graph.nodes().device(), graph.copy());
                           });
    }
} // namespace SushiSYCL::Api

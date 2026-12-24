/**************************************************************************/
/* graph_access.hpp                                                       */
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
 * @file graph_access.hpp
 * @brief Declares the functions of the library that build, record and launch graphs.
 * @author Mustafa Garip
 * @see modules/extension/oneapi_graph/README.md
 */

#pragma once

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/events/shared_queue_access.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    class SharedExecutable;
    class SharedGraph;

    /**
     * @brief Makes a graph without nodes and gives the caller its first share.
     *
     * @param nodes Is a queue made to record only, whose commands become the nodes; the graph takes a
     *        share of it.
     */
    [[nodiscard]] SUSHISYCL_API Status create_graph(SharedQueue& nodes,
                                                    SharedGraph*& graph) noexcept;

    /// @brief Takes a share of @p graph.
    SUSHISYCL_API void retain_graph(SharedGraph& graph) noexcept;

    /// @brief Gives a share of @p graph back; with the last one every recording ends.
    SUSHISYCL_API void release_graph(SharedGraph& graph) noexcept;

    /// @brief Lets @p graph get the commands of @p queue instead of the device.
    /// @return `Status::GraphMisuse` for a queue of another device or one another graph records.
    [[nodiscard]] SUSHISYCL_API Status start_recording(SharedGraph& graph,
                                                       SharedQueue& queue) noexcept;

    /// @brief Lets the device get the commands of @p queue again.
    /// @return `Status::GraphMisuse` for a queue another graph records.
    [[nodiscard]] SUSHISYCL_API Status stop_recording(SharedGraph& graph,
                                                      SharedQueue& queue) noexcept;

    /// @brief Lets the device get the commands of every queue again that @p graph records.
    SUSHISYCL_API void stop_every_recording(SharedGraph& graph) noexcept;

    /// @brief Prepares the nodes @p graph has now for launches and gives the caller the first share.
    /// @param is_updatable Says whether `update_executable` may change it later.
    [[nodiscard]] SUSHISYCL_API Status finalize_graph(const SharedGraph& graph, bool is_updatable,
                                                      SharedExecutable*& executable) noexcept;

    /// @brief Takes a share of @p executable.
    SUSHISYCL_API void retain_executable(SharedExecutable& executable) noexcept;

    /// @brief Gives a share of @p executable back; its launches end before it goes.
    SUSHISYCL_API void release_executable(SharedExecutable& executable) noexcept;

    /**
     * @brief Lets the launches of @p executable that follow run the commands of @p graph.
     *
     * @return `Status::TopologyMismatch` when the kinds of the nodes or what they wait for differ,
     *         and `Status::GraphMisuse` for an executable that is not updatable.
     */
    [[nodiscard]] SUSHISYCL_API Status update_executable(SharedExecutable& executable,
                                                         const SharedGraph& graph) noexcept;
} // namespace SushiSYCL::Api

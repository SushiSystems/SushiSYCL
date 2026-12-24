/**************************************************************************/
/* graph_share.hpp                                                        */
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
 * @file graph_share.hpp
 * @brief Declares the shares by which a program keeps its graphs.
 * @author Mustafa Garip
 * @see modules/extension/oneapi_graph/README.md
 */

#pragma once

#include <SushiSYCL/event_tickets/share.hpp>
#include <SushiSYCL/oneapi_graph/graph_access.hpp>

namespace SushiSYCL::Api
{
    /// @brief Counts the shares of a graph that gets nodes.
    struct GraphSharing
    {
            /// @brief Takes a share of @p graph.
            static void retain(SharedGraph& graph) noexcept
            {
                retain_graph(graph);
            }

            /// @brief Gives a share of @p graph back.
            static void release(SharedGraph& graph) noexcept
            {
                release_graph(graph);
            }
    };

    /// @brief Counts the shares of a graph that is launched.
    struct ExecutableSharing
    {
            /// @brief Takes a share of @p executable.
            static void retain(SharedExecutable& executable) noexcept
            {
                retain_executable(executable);
            }

            /// @brief Gives a share of @p executable back.
            static void release(SharedExecutable& executable) noexcept
            {
                release_executable(executable);
            }
    };

    /// @brief Keeps a graph that gets nodes, or holds none.
    using GraphShare = Share<SharedGraph, GraphSharing>;

    /// @brief Keeps a graph that is launched, or holds none.
    using ExecutableShare = Share<SharedExecutable, ExecutableSharing>;
} // namespace SushiSYCL::Api

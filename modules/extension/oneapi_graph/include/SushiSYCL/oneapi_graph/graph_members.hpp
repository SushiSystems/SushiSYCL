/**************************************************************************/
/* graph_members.hpp                                                      */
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
 * @file graph_members.hpp
 * @brief Defines how `sycl::queue` and `sycl::handler` launch a graph.
 * @author Mustafa Garip
 * @see modules/extension/oneapi_graph/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/oneapi_graph/command_graph.hpp>
#include <SushiSYCL/oneapi_graph/graph_share.hpp>
#include <SushiSYCL/queues/graph_state.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/queues/queue_commands.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        inline void
        handler::ext_oneapi_graph(ext::oneapi::experimental::command_graph<
                                  ext::oneapi::experimental::graph_state::executable>& graph)
        {
            refuse_local_memory();
            command_.keep(
                [share = SushiSYCL::Api::GraphAccess::share_of(graph)](
                    SushiSYCL::Api::QueueCommands& queue)
                {
                    queue.launch_graph(*share.get());
                });
        }

        inline event
        queue::ext_oneapi_graph(ext::oneapi::experimental::command_graph<
                                ext::oneapi::experimental::graph_state::executable>& graph)
        {
            return submit(
                [&graph](handler& group)
                {
                    group.ext_oneapi_graph(graph);
                });
        }

        inline event
        queue::ext_oneapi_graph(ext::oneapi::experimental::command_graph<
                                    ext::oneapi::experimental::graph_state::executable>& graph,
                                event earlier)
        {
            return submit(
                [&graph, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_graph(graph);
                });
        }

        inline event
        queue::ext_oneapi_graph(ext::oneapi::experimental::command_graph<
                                    ext::oneapi::experimental::graph_state::executable>& graph,
                                const std::vector<event>& earlier)
        {
            return submit(
                [&graph, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_graph(graph);
                });
        }

        namespace ext::oneapi::experimental
        {
            /// @brief Launches @p graph in @p launching, without an event.
            inline void execute_graph(queue launching,
                                      command_graph<graph_state::executable>& graph)
            {
                launching.ext_oneapi_graph(graph);
            }

            /// @brief Makes the launch of @p graph the command of @p group.
            inline void execute_graph(handler& group, command_graph<graph_state::executable>& graph)
            {
                group.ext_oneapi_graph(graph);
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

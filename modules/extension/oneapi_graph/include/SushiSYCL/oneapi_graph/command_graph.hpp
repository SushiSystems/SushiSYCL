/**************************************************************************/
/* command_graph.hpp                                                      */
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
 * @file command_graph.hpp
 * @brief Declares `sycl::ext::oneapi::experimental::command_graph`.
 * @author Mustafa Garip
 * @see modules/extension/oneapi_graph/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/context_access.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/exception_list.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/oneapi_graph/graph_access.hpp>
#include <SushiSYCL/oneapi_graph/graph_properties.hpp>
#include <SushiSYCL/oneapi_graph/graph_share.hpp>
#include <SushiSYCL/oneapi_graph/node.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/queues/failure_handler.hpp>
#include <SushiSYCL/queues/graph_state.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/queues/queue_access.hpp>

/// @brief Says that a program can record commands into a graph and launch it.
#define SUSHISYCL_EXT_GRAPH 1

namespace SushiSYCL::Api
{
    struct GraphAccess;

    /// @brief Returns a queue of @p target whose commands all become nodes of a graph.
    [[nodiscard]] inline QueueShare queue_for_nodes(const sycl::context& owner,
                                                    const sycl::device& target)
    {
        auto failures = std::make_unique<FailureHandler>(owner, sycl::async_handler());
        SharedQueue* nodes = nullptr;
        require(create_queue(DeviceAccess::handle_of(target), {false, false, true},
                             FailureHandler::callbacks_of(failures.get()), nodes),
                "a new graph");
        static_cast<void>(failures.release());
        return QueueShare(nodes);
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            template <graph_state State = graph_state::modifiable>
            class command_graph;

            /// @brief Is a graph that queues launch as one command; copies share it, and any thread
            /// may use it.
            template <>
            class command_graph<graph_state::executable>
            {
                public:
                    command_graph() = delete;

                    /**
                     * @brief Lets the launches that follow run the commands of @p graph.
                     *
                     * Launches given before keep the commands they had.
                     * @throws sycl::exception with `errc::invalid` when the graph was not finalized
                     *         as `updatable`, when @p graph belongs to another device, or when its
                     *         nodes differ in more than their arguments, ranges and addresses.
                     */
                    void update(const command_graph<graph_state::modifiable>& graph);

                    friend bool operator==(const command_graph& left,
                                           const command_graph& right) noexcept
                    {
                        return left.graph_.get() == right.graph_.get();
                    }

                    friend bool operator!=(const command_graph& left,
                                           const command_graph& right) noexcept
                    {
                        return !(left == right);
                    }

                private:
                    friend struct SushiSYCL::Api::GraphAccess;

                    /// @brief Holds @p graph.
                    explicit command_graph(SushiSYCL::Api::ExecutableShare graph) noexcept
                        : graph_(std::move(graph))
                    {
                    }

                    SushiSYCL::Api::ExecutableShare graph_;
            };

            /**
             * @brief Is a graph that gets nodes; copies share it, and any thread may use it.
             *
             * Nodes come from command groups given to `add` and from queues that record. What a node
             * waits for was there before it, so a graph has no cycle.
             */
            template <>
            class command_graph<graph_state::modifiable>
            {
                public:
                    /// @brief Is an empty graph for @p target, a device of @p owner.
                    /// @throws sycl::exception with `errc::invalid` for a device of another context.
                    command_graph(const context& owner, const device& target,
                                  const property_list& /*properties*/ = {})
                    {
                        if (!SushiSYCL::Api::ContextAccess::holds(owner, target))
                        {
                            throw exception(make_error_code(errc::invalid),
                                            "the device of a graph belongs to its context");
                        }
                        SushiSYCL::Api::QueueShare nodes =
                            SushiSYCL::Api::queue_for_nodes(owner, target);
                        SushiSYCL::Api::SharedGraph* graph = nullptr;
                        SushiSYCL::Api::require(SushiSYCL::Api::create_graph(*nodes.get(), graph),
                                                "a new graph");
                        record_ = std::make_shared<const Record>(
                            Record{target, std::move(nodes), SushiSYCL::Api::GraphShare(graph)});
                    }

                    /// @brief Is an empty graph for the device of @p launching.
                    explicit command_graph(const queue& launching,
                                           const property_list& properties = {})
                        : command_graph(launching.get_context(), launching.get_device(), properties)
                    {
                    }

                    /// @brief Adds a node without work behind those @p properties name.
                    node add(const property_list& properties = {})
                    {
                        const auto no_command = [](handler&)
                        {
                        };
                        return add(no_command, properties);
                    }

                    /**
                     * @brief Adds the command that @p group gives a handler, behind the nodes that
                     *        @p properties and the handler's `depends_on` name.
                     *
                     * @throws sycl::exception with `errc::invalid` for a host task, a command with
                     *         accessors, a launch of another graph, a barrier, the use of a semaphore,
                     *         and a dependency on what is no node of the graph.
                     */
                    template <
                        typename CommandGroup,
                        std::enable_if_t<std::is_invocable_v<CommandGroup&, handler&>, int> = 0>
                    node add(CommandGroup group, const property_list& properties = {})
                    {
                        const auto behind_nodes = [&group, &properties](handler& command)
                        {
                            depend_on_nodes(command, properties);
                            group(command);
                        };
                        return SushiSYCL::Api::NodeAccess::make(
                            SushiSYCL::Api::HandlerAccess::submit(record_->nodes, record_->target,
                                                                  behind_nodes));
                    }

                    /**
                     * @brief Lets the graph get the commands of @p recorded in place of the device.
                     *
                     * The events of those commands are for the graph alone: a later command of it may
                     * depend on them, and nobody can wait for them.
                     * @throws sycl::exception with `errc::invalid` for a queue of another device and
                     *         for one another graph records.
                     */
                    void begin_recording(queue& recorded, const property_list& /*properties*/ = {})
                    {
                        SushiSYCL::Api::require(
                            SushiSYCL::Api::start_recording(
                                *record_->graph.get(),
                                *SushiSYCL::Api::QueueAccess::share_of(recorded).get()),
                            "the recording of a queue");
                    }

                    /// @brief Lets the graph get the commands of all of @p recorded.
                    void begin_recording(const std::vector<queue>& recorded,
                                         const property_list& properties = {})
                    {
                        for (queue one : recorded)
                        {
                            begin_recording(one, properties);
                        }
                    }

                    /// @brief Lets the device get the commands of every queue again that the graph
                    /// records.
                    void end_recording()
                    {
                        SushiSYCL::Api::stop_every_recording(*record_->graph.get());
                    }

                    /// @brief Lets the device get the commands of @p recorded again.
                    /// @throws sycl::exception with `errc::invalid` for a queue another graph records.
                    void end_recording(queue& recorded)
                    {
                        SushiSYCL::Api::require(
                            SushiSYCL::Api::stop_recording(
                                *record_->graph.get(),
                                *SushiSYCL::Api::QueueAccess::share_of(recorded).get()),
                            "the end of a recording");
                    }

                    /// @brief Lets the device get the commands of all of @p recorded again.
                    void end_recording(const std::vector<queue>& recorded)
                    {
                        for (queue one : recorded)
                        {
                            end_recording(one);
                        }
                    }

                    /// @brief Returns the nodes the graph has now in the form a queue launches; with
                    /// `property::graph::updatable` that can take other commands later.
                    [[nodiscard]] command_graph<graph_state::executable>
                    finalize(const property_list& properties = {}) const;

                    friend bool operator==(const command_graph& left,
                                           const command_graph& right) noexcept
                    {
                        return left.record_ == right.record_;
                    }

                    friend bool operator!=(const command_graph& left,
                                           const command_graph& right) noexcept
                    {
                        return !(left == right);
                    }

                private:
                    friend struct SushiSYCL::Api::GraphAccess;

                    /// @brief Holds what the copies of a graph share.
                    struct Record
                    {
                            device target;                    /**< Runs the commands. */
                            SushiSYCL::Api::QueueShare nodes; /**< Takes the groups of `add`. */
                            SushiSYCL::Api::GraphShare graph; /**< Holds the library's graph. */
                    };

                    /// @brief Lets @p command wait for the nodes @p properties name.
                    static void depend_on_nodes(handler& command, const property_list& properties)
                    {
                        if (!properties.has_property<property::node::depends_on>())
                        {
                            return;
                        }
                        for (const node& earlier :
                             properties.get_property<property::node::depends_on>()
                                 .get_dependencies())
                        {
                            command.depends_on(SushiSYCL::Api::NodeAccess::event_of(earlier));
                        }
                    }

                    std::shared_ptr<const Record> record_;
            };

            /// @brief Lets a program leave the state out: what it constructs itself gets nodes.
            command_graph(const context&, const device&, const property_list& = {})
                -> command_graph<graph_state::modifiable>;

            /// @brief Lets a program leave the state out for the device of a queue, too.
            command_graph(const queue&, const property_list& = {})
                -> command_graph<graph_state::modifiable>;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Joins the graphs of a program with those of the library.
    struct GraphAccess
    {
            using Modifiable = sycl::ext::oneapi::experimental::command_graph<
                sycl::ext::oneapi::experimental::graph_state::modifiable>;
            using Executable = sycl::ext::oneapi::experimental::command_graph<
                sycl::ext::oneapi::experimental::graph_state::executable>;

            /// @brief Returns the graph that holds @p share.
            [[nodiscard]] static Executable make(ExecutableShare share) noexcept
            {
                return Executable(std::move(share));
            }

            /// @brief Returns the library's graph of @p graph, which gets nodes.
            [[nodiscard]] static SharedGraph& graph_of(const Modifiable& graph) noexcept
            {
                return *graph.record_->graph.get();
            }

            /// @brief Returns the share of @p graph, which is launched.
            [[nodiscard]] static const ExecutableShare& share_of(const Executable& graph) noexcept
            {
                return graph.graph_;
            }
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            inline void command_graph<graph_state::executable>::update(
                const command_graph<graph_state::modifiable>& graph)
            {
                SushiSYCL::Api::require(
                    SushiSYCL::Api::update_executable(*graph_.get(),
                                                      SushiSYCL::Api::GraphAccess::graph_of(graph)),
                    "the update of a graph");
            }

            inline command_graph<graph_state::executable>
            command_graph<graph_state::modifiable>::finalize(const property_list& properties) const
            {
                SushiSYCL::Api::SharedExecutable* executable = nullptr;
                SushiSYCL::Api::require(SushiSYCL::Api::finalize_graph(
                                            *record_->graph.get(),
                                            properties.has_property<property::graph::updatable>(),
                                            executable),
                                        "the preparation of a graph");
                return SushiSYCL::Api::GraphAccess::make(
                    SushiSYCL::Api::ExecutableShare(executable));
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

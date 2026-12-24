/**************************************************************************/
/* driver_graphs.hpp                                                      */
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
 * @file driver_graphs.hpp
 * @brief Declares DriverGraphs, the calls to graphs that the vendors share.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <span>
#include <utility>
#include <variant>
#include <vector>

#include <SushiSYCL/cuda_interface/graph_nodes.hpp>
#include <SushiSYCL/cuda_interface/launch_argument.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/node_graph_calls.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Says where a new node goes.
    struct NodePlace
    {
            void** node;                       /**< Gets the node. */
            void* graph;                       /**< Is the graph. */
            const std::vector<void*>& earlier; /**< Lists the nodes it waits for. */
    };

    /// @brief Names a node of a graph that is ready to launch.
    struct LaunchedNode
    {
            void* launch; /**< Is what is launched. */
            void* node;   /**< Is the node. */
    };

    /// @brief Builds, updates and launches graphs; the vendor adds the nodes of its copies and sets.
    template <Vendor Type>
    class DriverGraphs : public GpuBackend::NodeGraphCalls
    {
            using KernelNode = typename Type::Api::KernelNode;

        public:
            [[nodiscard]] Result<GpuBackend::GraphHandle> create_graph() final
            {
                void* graph = nullptr;
                const Status status = device_->call(device_->api().graph_create, &graph, 0U);
                if (status != Status::Ok)
                {
                    return status;
                }
                return GpuBackend::handle_of<GpuBackend::GraphHandle>(graph);
            }

            void destroy_graph(GpuBackend::GraphHandle graph) noexcept final
            {
                static_cast<void>(device_->call(device_->api().graph_destroy,
                                                GpuBackend::object_of<void*>(graph)));
            }

            [[nodiscard]] Result<GpuBackend::NodeHandle>
            add_node(GpuBackend::GraphHandle graph, const GpuBackend::DriverCommand& command,
                     std::span<const GpuBackend::NodeHandle> earlier) final
            {
                if (const Status entered = device_->enter(); entered != Status::Ok)
                {
                    return entered;
                }
                std::vector<void*> waits;
                waits.reserve(earlier.size());
                for (const GpuBackend::NodeHandle node : earlier)
                {
                    waits.push_back(GpuBackend::object_of<void*>(node));
                }
                void* node = nullptr;
                const NodePlace place{&node, GpuBackend::object_of<void*>(graph), waits};
                const Status added = std::visit(
                    [&](const auto& work)
                    {
                        return add(place, work);
                    },
                    command);
                if (added != Status::Ok)
                {
                    return added;
                }
                return GpuBackend::handle_of<GpuBackend::NodeHandle>(node);
            }

            [[nodiscard]] Result<GpuBackend::GraphLaunchHandle>
            prepare(GpuBackend::GraphHandle graph) final
            {
                void* launch = nullptr;
                const Status status = device_->call(device_->api().graph_instantiate, &launch,
                                                    GpuBackend::object_of<void*>(graph), 0ULL);
                if (status != Status::Ok)
                {
                    return status;
                }
                return GpuBackend::handle_of<GpuBackend::GraphLaunchHandle>(launch);
            }

            void destroy_launch(GpuBackend::GraphLaunchHandle launch) noexcept final
            {
                static_cast<void>(device_->call(device_->api().graph_exec_destroy,
                                                GpuBackend::object_of<void*>(launch)));
            }

            [[nodiscard]] bool can_replace(const GpuBackend::DriverCommand& /*now*/,
                                           const GpuBackend::DriverCommand& next) override
            {
                return !std::holds_alternative<GpuBackend::RowCopy>(next);
            }

            Status replace(GpuBackend::GraphLaunchHandle launch, GpuBackend::NodeHandle node,
                           const GpuBackend::DriverCommand& command) final
            {
                if (const Status entered = device_->enter(); entered != Status::Ok)
                {
                    return entered;
                }
                const LaunchedNode place{GpuBackend::object_of<void*>(launch),
                                         GpuBackend::object_of<void*>(node)};
                return std::visit(
                    [&](const auto& work)
                    {
                        return change(place, work);
                    },
                    command);
            }

            Status launch(GpuBackend::GraphLaunchHandle launch,
                          GpuBackend::StreamHandle stream) final
            {
                return device_->call(device_->api().graph_launch,
                                     GpuBackend::object_of<void*>(launch),
                                     GpuBackend::object_of<void*>(stream));
            }

        protected:
            /// @brief Calls the driver through @p device.
            explicit DriverGraphs(std::shared_ptr<const OpenDevice<Type>> device) noexcept
                : device_(std::move(device))
            {
            }

            /// @brief Returns the device.
            [[nodiscard]] const OpenDevice<Type>& device() const noexcept
            {
                return *device_;
            }

        private:
            /// @brief Adds a node that copies bytes; the device is entered, as for all of these.
            virtual Status add(const NodePlace& place, const GpuBackend::ByteCopy& copy) = 0;

            /// @brief Adds a node that copies rows.
            virtual Status add(const NodePlace& place, const GpuBackend::RowCopy& rows) = 0;

            /// @brief Adds a node that sets memory.
            virtual Status add(const NodePlace& place, const GpuBackend::ByteSet& set) = 0;

            /// @brief Lets a node that copies bytes do @p copy.
            virtual Status change(const LaunchedNode& place, const GpuBackend::ByteCopy& copy) = 0;

            /// @brief Lets a node that sets memory do @p set.
            virtual Status change(const LaunchedNode& place, const GpuBackend::ByteSet& set) = 0;

            /// @brief Adds a node without work.
            Status add(const NodePlace& place, std::monostate /*nothing*/)
            {
                return device_->call(device_->api().graph_add_empty_node, place.node, place.graph,
                                     place.earlier.data(), place.earlier.size());
            }

            /// @brief Adds a node that launches a kernel.
            Status add(const NodePlace& place, const GpuBackend::GridLaunch& launch)
            {
                LaunchArgument argument(launch, Type::K_LAUNCH_END);
                const auto kernel = kernel_node<KernelNode>(launch, argument);
                return device_->call(device_->api().graph_add_kernel_node, place.node, place.graph,
                                     place.earlier.data(), place.earlier.size(), &kernel);
            }

            /// @brief Lets a node that launches a kernel do @p launch.
            Status change(const LaunchedNode& place, const GpuBackend::GridLaunch& launch)
            {
                LaunchArgument argument(launch, Type::K_LAUNCH_END);
                const auto kernel = kernel_node<KernelNode>(launch, argument);
                return device_->call(device_->api().graph_exec_kernel_node_set_params, place.launch,
                                     place.node, &kernel);
            }

            /// @brief Refuses a command that `can_replace` never allows.
            template <typename Other>
            Status change(const LaunchedNode& /*place*/, const Other& /*command*/)
            {
                return Status::Unsupported;
            }

            std::shared_ptr<const OpenDevice<Type>> device_;
    };
} // namespace SushiSYCL::CudaInterface

/**************************************************************************/
/* hip_graphs.cpp                                                         */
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
 * @file hip_graphs.cpp
 * @brief Implements HipGraphs.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_graphs.hpp"

#include <cstddef>
#include <utility>
#include <variant>
#include <vector>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>

#include "hip_launch_argument.hpp"

namespace SushiSYCL::HipBackend
{
    using GpuBackend::ByteCopy;
    using GpuBackend::ByteSet;
    using GpuBackend::DriverCommand;
    using GpuBackend::GraphHandle;
    using GpuBackend::GraphLaunchHandle;
    using GpuBackend::GridLaunch;
    using GpuBackend::handle_of;
    using GpuBackend::NodeHandle;
    using GpuBackend::object_of;
    using GpuBackend::RowCopy;

    namespace
    {
        /// @brief Returns @p launch as a node, whose kernel object @p argument describes.
        HipKernelNode kernel_node(const GridLaunch& launch, HipLaunchArgument& argument) noexcept
        {
            HipKernelNode node;
            node.function = object_of<void*>(launch.kernel);
            node.counts = {launch.counts[2], launch.counts[1], launch.counts[0]};
            node.sizes = {launch.sizes[2], launch.sizes[1], launch.sizes[0]};
            node.shared_bytes = launch.dynamic_local_size;
            node.extra = argument.extra();
            return node;
        }

        /// @brief Returns @p pointer as one side of the copy @p rows, whose rows are @p stride apart.
        HipCopySide side_of(const void* pointer, std::size_t stride, const RowCopy& rows) noexcept
        {
            HipCopySide side;
            side.pointer = const_cast<void*>(pointer);
            side.pitch = stride;
            side.width = rows.row_size;
            side.height = rows.row_count;
            return side;
        }

        /// @brief Returns @p rows as a node.
        HipCopyNode copy_node(const RowCopy& rows) noexcept
        {
            HipCopyNode node;
            node.source = side_of(rows.source, rows.source_stride, rows);
            node.destination = side_of(rows.destination, rows.destination_stride, rows);
            node.extent = {rows.row_size, rows.row_count, 1};
            return node;
        }

        /// @brief Returns @p set as a node.
        HipSetNode set_node(const ByteSet& set) noexcept
        {
            HipSetNode node;
            node.destination = set.destination;
            node.value = set.pattern.bits;
            node.element_size = set.pattern.size;
            node.width = set.count;
            return node;
        }

        /// @brief Adds a node with the command it is called for.
        struct AddNode
        {
                const HipOpenDevice& device; /**< Calls the driver. */
                void** node;                 /**< Gets the node. */
                void* graph;                 /**< Is the graph. */
                void* const* earlier;        /**< Points to the nodes it waits for. */
                std::size_t earlier_count;   /**< Counts them. */

                Status operator()(std::monostate /*nothing*/) const
                {
                    return device.call("hipGraphAddEmptyNode", device.api().graph_add_empty_node,
                                       node, graph, earlier, earlier_count);
                }

                Status operator()(const GridLaunch& launch) const
                {
                    HipLaunchArgument argument(launch);
                    const HipKernelNode kernel = kernel_node(launch, argument);
                    return device.call("hipGraphAddKernelNode", device.api().graph_add_kernel_node,
                                       node, graph, earlier, earlier_count, &kernel);
                }

                Status operator()(const ByteSet& set) const
                {
                    const HipSetNode filled = set_node(set);
                    return device.call("hipGraphAddMemsetNode", device.api().graph_add_memset_node,
                                       node, graph, earlier, earlier_count, &filled);
                }

                Status operator()(const ByteCopy& copy) const
                {
                    return device.call("hipGraphAddMemcpyNode1D",
                                       device.api().graph_add_memcpy_node_1d, node, graph, earlier,
                                       earlier_count, copy.destination, copy.source, copy.size,
                                       K_COPY_BY_ADDRESS);
                }

                Status operator()(const RowCopy& rows) const
                {
                    const HipCopyNode copied = copy_node(rows);
                    return device.call("hipGraphAddMemcpyNode", device.api().graph_add_memcpy_node,
                                       node, graph, earlier, earlier_count, &copied);
                }
        };

        /// @brief Puts the command it is called for in the place of a node's.
        struct ReplaceNode
        {
                const HipOpenDevice& device; /**< Calls the driver. */
                void* launch;                /**< Is what is launched. */
                void* node;                  /**< Is the node. */

                Status operator()(const GridLaunch& next) const
                {
                    HipLaunchArgument argument(next);
                    const HipKernelNode kernel = kernel_node(next, argument);
                    return device.call("hipGraphExecKernelNodeSetParams",
                                       device.api().graph_exec_kernel_node_set_params, launch, node,
                                       &kernel);
                }

                Status operator()(const ByteCopy& next) const
                {
                    return device.call("hipGraphExecMemcpyNodeSetParams1D",
                                       device.api().graph_exec_memcpy_node_set_params_1d, launch,
                                       node, next.destination, next.source, next.size,
                                       K_COPY_BY_ADDRESS);
                }

                Status operator()(const ByteSet& next) const
                {
                    const HipSetNode set = set_node(next);
                    return device.call("hipGraphExecMemsetNodeSetParams",
                                       device.api().graph_exec_memset_node_set_params, launch, node,
                                       &set);
                }

                template <typename Other>
                Status operator()(const Other& /*next*/) const
                {
                    return Status::Unsupported;
                }
        };
    } // namespace

    HipGraphs::HipGraphs(std::shared_ptr<const HipOpenDevice> device) noexcept
        : device_(std::move(device))
    {
    }

    Result<GraphHandle> HipGraphs::create_graph()
    {
        void* graph = nullptr;
        const Status status =
            device_->call("hipGraphCreate", device_->api().graph_create, &graph, 0U);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<GraphHandle>(graph);
    }

    void HipGraphs::destroy_graph(GraphHandle graph) noexcept
    {
        static_cast<void>(device_->call("hipGraphDestroy", device_->api().graph_destroy,
                                        object_of<void*>(graph)));
    }

    Result<NodeHandle> HipGraphs::add_node(GraphHandle graph, const DriverCommand& command,
                                           std::span<const NodeHandle> earlier)
    {
        std::vector<void*> waits;
        waits.reserve(earlier.size());
        for (const NodeHandle node : earlier)
        {
            waits.push_back(object_of<void*>(node));
        }
        void* node = nullptr;
        const Status added = std::visit(
            AddNode{*device_, &node, object_of<void*>(graph), waits.data(), waits.size()}, command);
        if (added != Status::Ok)
        {
            return added;
        }
        return handle_of<NodeHandle>(node);
    }

    Result<GraphLaunchHandle> HipGraphs::prepare(GraphHandle graph)
    {
        void* launch = nullptr;
        const Status status =
            device_->call("hipGraphInstantiate", device_->api().graph_instantiate, &launch,
                          object_of<void*>(graph), static_cast<void**>(nullptr),
                          static_cast<char*>(nullptr), std::size_t{0});
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<GraphLaunchHandle>(launch);
    }

    void HipGraphs::destroy_launch(GraphLaunchHandle launch) noexcept
    {
        static_cast<void>(device_->call("hipGraphExecDestroy", device_->api().graph_exec_destroy,
                                        object_of<void*>(launch)));
    }

    bool HipGraphs::can_replace(const DriverCommand& /*now*/, const DriverCommand& next)
    {
        return !std::holds_alternative<RowCopy>(next);
    }

    Status HipGraphs::replace(GraphLaunchHandle launch, NodeHandle node,
                              const DriverCommand& command)
    {
        return std::visit(ReplaceNode{*device_, object_of<void*>(launch), object_of<void*>(node)},
                          command);
    }

    Status HipGraphs::launch(GraphLaunchHandle launch, GpuBackend::StreamHandle stream)
    {
        return device_->call("hipGraphLaunch", device_->api().graph_launch,
                             object_of<void*>(launch), object_of<void*>(stream));
    }
} // namespace SushiSYCL::HipBackend

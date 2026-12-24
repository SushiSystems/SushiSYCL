/**************************************************************************/
/* cuda_graphs.cpp                                                        */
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
 * @file cuda_graphs.cpp
 * @brief Implements CudaGraphs.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_graphs.hpp"

#include <cstddef>
#include <utility>
#include <variant>
#include <vector>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>

#include "cuda_addresses.hpp"
#include "cuda_launch_argument.hpp"

namespace SushiSYCL::CudaBackend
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
        CudaKernelNode kernel_node(const GridLaunch& launch, CudaLaunchArgument& argument) noexcept
        {
            CudaKernelNode node;
            node.function = object_of<void*>(launch.kernel);
            node.counts = {launch.counts[2], launch.counts[1], launch.counts[0]};
            node.sizes = {launch.sizes[2], launch.sizes[1], launch.sizes[0]};
            node.shared_bytes = launch.dynamic_local_size;
            node.extra = argument.extra();
            return node;
        }

        /// @brief Returns @p pointer as one side of a copy of rows @p stride apart.
        CudaCopySide side_of(const CudaApi& api, const void* pointer, std::size_t stride) noexcept
        {
            CudaCopySide side;
            side.type = memory_type_of(api, pointer);
            side.host = pointer;
            side.device = address_of(pointer);
            side.pitch = stride;
            return side;
        }

        /// @brief Returns @p rows as a node.
        CudaCopyNode copy_node(const CudaApi& api, const RowCopy& rows) noexcept
        {
            CudaCopyNode node;
            node.source = side_of(api, rows.source, rows.source_stride);
            node.destination = side_of(api, rows.destination, rows.destination_stride);
            node.width = rows.row_size;
            node.height = rows.row_count;
            return node;
        }

        /// @brief Returns @p copy as a node of one row.
        CudaCopyNode copy_node(const CudaApi& api, const ByteCopy& copy) noexcept
        {
            return copy_node(
                api, RowCopy{copy.destination, copy.size, copy.source, copy.size, copy.size, 1});
        }

        /// @brief Returns @p set as a node.
        CudaSetNode set_node(const ByteSet& set) noexcept
        {
            CudaSetNode node;
            node.destination = address_of(set.destination);
            node.value = set.pattern.bits;
            node.element_size = set.pattern.size;
            node.width = set.count;
            return node;
        }

        /// @brief Adds a node with the command it is called for.
        struct AddNode
        {
                const CudaOpenDevice& device; /**< Calls the driver. */
                void** node;                  /**< Gets the node. */
                void* graph;                  /**< Is the graph. */
                void* const* earlier;         /**< Points to the nodes it waits for. */
                std::size_t earlier_count;    /**< Counts them. */

                Status operator()(std::monostate /*nothing*/) const
                {
                    return device.call("cuGraphAddEmptyNode", device.api().graph_add_empty_node,
                                       node, graph, earlier, earlier_count);
                }

                Status operator()(const GridLaunch& launch) const
                {
                    CudaLaunchArgument argument(launch);
                    const CudaKernelNode kernel = kernel_node(launch, argument);
                    return device.call("cuGraphAddKernelNode", device.api().graph_add_kernel_node,
                                       node, graph, earlier, earlier_count, &kernel);
                }

                Status operator()(const ByteSet& set) const
                {
                    const CudaSetNode filled = set_node(set);
                    return device.call("cuGraphAddMemsetNode", device.api().graph_add_memset_node,
                                       node, graph, earlier, earlier_count, &filled,
                                       device.context());
                }

                template <typename Copy>
                Status operator()(const Copy& copy) const
                {
                    const CudaCopyNode copied = copy_node(device.api(), copy);
                    return device.call("cuGraphAddMemcpyNode", device.api().graph_add_memcpy_node,
                                       node, graph, earlier, earlier_count, &copied,
                                       device.context());
                }
        };

        /// @brief Puts the command it is called for in the place of a node's.
        struct ReplaceNode
        {
                const CudaOpenDevice& device; /**< Calls the driver. */
                void* launch;                 /**< Is what is launched. */
                void* node;                   /**< Is the node. */

                Status operator()(const GridLaunch& next) const
                {
                    CudaLaunchArgument argument(next);
                    const CudaKernelNode kernel = kernel_node(next, argument);
                    return device.call("cuGraphExecKernelNodeSetParams",
                                       device.api().graph_exec_kernel_node_set_params, launch, node,
                                       &kernel);
                }

                Status operator()(const ByteCopy& next) const
                {
                    const CudaCopyNode copy = copy_node(device.api(), next);
                    return device.call("cuGraphExecMemcpyNodeSetParams",
                                       device.api().graph_exec_memcpy_node_set_params, launch, node,
                                       &copy, device.context());
                }

                Status operator()(const ByteSet& next) const
                {
                    const CudaSetNode set = set_node(next);
                    return device.call("cuGraphExecMemsetNodeSetParams",
                                       device.api().graph_exec_memset_node_set_params, launch, node,
                                       &set, device.context());
                }

                template <typename Other>
                Status operator()(const Other& /*next*/) const
                {
                    return Status::Unsupported;
                }
        };
    } // namespace

    CudaGraphs::CudaGraphs(std::shared_ptr<const CudaOpenDevice> device) noexcept
        : device_(std::move(device))
    {
    }

    Result<GraphHandle> CudaGraphs::create_graph()
    {
        void* graph = nullptr;
        const Status status =
            device_->call("cuGraphCreate", device_->api().graph_create, &graph, 0U);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<GraphHandle>(graph);
    }

    void CudaGraphs::destroy_graph(GraphHandle graph) noexcept
    {
        static_cast<void>(
            device_->call("cuGraphDestroy", device_->api().graph_destroy, object_of<void*>(graph)));
    }

    Result<NodeHandle> CudaGraphs::add_node(GraphHandle graph, const DriverCommand& command,
                                            std::span<const NodeHandle> earlier)
    {
        const Status entered = device_->enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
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

    Result<GraphLaunchHandle> CudaGraphs::prepare(GraphHandle graph)
    {
        void* launch = nullptr;
        const Status status =
            device_->call("cuGraphInstantiateWithFlags", device_->api().graph_instantiate, &launch,
                          object_of<void*>(graph), 0ULL);
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<GraphLaunchHandle>(launch);
    }

    void CudaGraphs::destroy_launch(GraphLaunchHandle launch) noexcept
    {
        static_cast<void>(device_->call("cuGraphExecDestroy", device_->api().graph_exec_destroy,
                                        object_of<void*>(launch)));
    }

    bool CudaGraphs::can_replace(const DriverCommand& now, const DriverCommand& next)
    {
        const auto* const old_copy = std::get_if<ByteCopy>(&now);
        const auto* const new_copy = std::get_if<ByteCopy>(&next);
        if (old_copy != nullptr && new_copy != nullptr)
        {
            const CudaApi& api = device_->api();
            return device_->enter() == Status::Ok &&
                   memory_type_of(api, old_copy->source) == memory_type_of(api, new_copy->source) &&
                   memory_type_of(api, old_copy->destination) ==
                       memory_type_of(api, new_copy->destination);
        }
        return !std::holds_alternative<RowCopy>(next);
    }

    Status CudaGraphs::replace(GraphLaunchHandle launch, NodeHandle node,
                               const DriverCommand& command)
    {
        const Status entered = device_->enter();
        return entered == Status::Ok ? std::visit(ReplaceNode{*device_, object_of<void*>(launch),
                                                              object_of<void*>(node)},
                                                  command)
                                     : entered;
    }

    Status CudaGraphs::launch(GraphLaunchHandle launch, GpuBackend::StreamHandle stream)
    {
        return device_->call("cuGraphLaunch", device_->api().graph_launch, object_of<void*>(launch),
                             object_of<void*>(stream));
    }
} // namespace SushiSYCL::CudaBackend

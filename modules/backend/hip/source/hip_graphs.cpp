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
 * @brief Describes copies and sets as nodes of HIP.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_graphs.hpp"

#include <cstddef>
#include <utility>

#include <SushiSYCL/cuda_interface/graph_nodes.hpp>

namespace SushiSYCL::HipBackend
{
    using CudaInterface::LaunchedNode;
    using CudaInterface::NodePlace;
    using GpuBackend::ByteCopy;
    using GpuBackend::ByteSet;
    using GpuBackend::RowCopy;

    namespace
    {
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
    } // namespace

    HipGraphs::HipGraphs(std::shared_ptr<const HipDevice> device) noexcept
        : DriverGraphs(std::move(device))
    {
    }

    Status HipGraphs::add(const NodePlace& place, const ByteCopy& copy)
    {
        return device().call(device().api().graph_add_memcpy_node_1d, place.node, place.graph,
                             place.earlier.data(), place.earlier.size(), copy.destination,
                             copy.source, copy.size, K_COPY_BY_ADDRESS);
    }

    Status HipGraphs::add(const NodePlace& place, const RowCopy& rows)
    {
        HipCopyNode node;
        node.source = side_of(rows.source, rows.source_stride, rows);
        node.destination = side_of(rows.destination, rows.destination_stride, rows);
        node.extent = {rows.row_size, rows.row_count, 1};
        return device().call(device().api().graph_add_memcpy_node, place.node, place.graph,
                             place.earlier.data(), place.earlier.size(), &node);
    }

    Status HipGraphs::add(const NodePlace& place, const ByteSet& set)
    {
        const auto node = CudaInterface::set_node<HipSetNode>(set);
        return device().call(device().api().graph_add_memset_node, place.node, place.graph,
                             place.earlier.data(), place.earlier.size(), &node);
    }

    Status HipGraphs::change(const LaunchedNode& place, const ByteCopy& copy)
    {
        return device().call(device().api().graph_exec_memcpy_node_set_params_1d, place.launch,
                             place.node, copy.destination, copy.source, copy.size,
                             K_COPY_BY_ADDRESS);
    }

    Status HipGraphs::change(const LaunchedNode& place, const ByteSet& set)
    {
        const auto node = CudaInterface::set_node<HipSetNode>(set);
        return device().call(device().api().graph_exec_memset_node_set_params, place.launch,
                             place.node, &node);
    }
} // namespace SushiSYCL::HipBackend

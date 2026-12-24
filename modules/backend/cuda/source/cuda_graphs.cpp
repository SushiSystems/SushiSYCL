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
 * @brief Describes copies and sets as nodes of CUDA.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_graphs.hpp"

#include <cstddef>
#include <utility>
#include <variant>

#include <SushiSYCL/cuda_interface/driver_address.hpp>
#include <SushiSYCL/cuda_interface/graph_nodes.hpp>

#include "cuda_memory_type.hpp"

namespace SushiSYCL::CudaBackend
{
    using CudaInterface::LaunchedNode;
    using CudaInterface::NodePlace;
    using GpuBackend::ByteCopy;
    using GpuBackend::ByteSet;
    using GpuBackend::DriverCommand;
    using GpuBackend::RowCopy;

    namespace
    {
        /// @brief Returns @p pointer as one side of a copy of rows @p stride apart.
        CudaCopySide side_of(const CudaApi& api, const void* pointer, std::size_t stride) noexcept
        {
            CudaCopySide side;
            side.type = memory_type_of(api, pointer);
            side.host = pointer;
            side.device = CudaInterface::address_of<CudaAddress>(pointer);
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

        /// @brief Returns @p copy as a copy of one row.
        RowCopy one_row_of(const ByteCopy& copy) noexcept
        {
            return {copy.destination, copy.size, copy.source, copy.size, copy.size, 1};
        }
    } // namespace

    CudaGraphs::CudaGraphs(std::shared_ptr<const CudaDevice> device) noexcept
        : DriverGraphs(std::move(device))
    {
    }

    bool CudaGraphs::can_replace(const DriverCommand& now, const DriverCommand& next)
    {
        const auto* const old_copy = std::get_if<ByteCopy>(&now);
        const auto* const new_copy = std::get_if<ByteCopy>(&next);
        if (old_copy != nullptr && new_copy != nullptr)
        {
            const CudaApi& api = device().api();
            return device().enter() == Status::Ok &&
                   memory_type_of(api, old_copy->source) == memory_type_of(api, new_copy->source) &&
                   memory_type_of(api, old_copy->destination) ==
                       memory_type_of(api, new_copy->destination);
        }
        return DriverGraphs::can_replace(now, next);
    }

    Status CudaGraphs::add(const NodePlace& place, const ByteCopy& copy)
    {
        return add(place, one_row_of(copy));
    }

    Status CudaGraphs::add(const NodePlace& place, const RowCopy& rows)
    {
        const CudaCopyNode node = copy_node(device().api(), rows);
        return device().call(device().api().graph_add_memcpy_node, place.node, place.graph,
                             place.earlier.data(), place.earlier.size(), &node,
                             device().context().handle());
    }

    Status CudaGraphs::add(const NodePlace& place, const ByteSet& set)
    {
        const auto node = CudaInterface::set_node<CudaSetNode>(set);
        return device().call(device().api().graph_add_memset_node, place.node, place.graph,
                             place.earlier.data(), place.earlier.size(), &node,
                             device().context().handle());
    }

    Status CudaGraphs::change(const LaunchedNode& place, const ByteCopy& copy)
    {
        const CudaCopyNode node = copy_node(device().api(), one_row_of(copy));
        return device().call(device().api().graph_exec_memcpy_node_set_params, place.launch,
                             place.node, &node, device().context().handle());
    }

    Status CudaGraphs::change(const LaunchedNode& place, const ByteSet& set)
    {
        const auto node = CudaInterface::set_node<CudaSetNode>(set);
        return device().call(device().api().graph_exec_memset_node_set_params, place.launch,
                             place.node, &node, device().context().handle());
    }
} // namespace SushiSYCL::CudaBackend

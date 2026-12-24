/**************************************************************************/
/* graph_nodes.hpp                                                        */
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
 * @file graph_nodes.hpp
 * @brief Fills in the nodes of a graph that both drivers describe by the same members.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <SushiSYCL/cuda_interface/driver_address.hpp>
#include <SushiSYCL/cuda_interface/launch_argument.hpp>
#include <SushiSYCL/gpu_driver/driver_graph.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Returns @p launch as a node, whose kernel object @p argument describes.
    template <typename Node>
    [[nodiscard]] Node kernel_node(const GpuBackend::GridLaunch& launch,
                                   LaunchArgument& argument) noexcept
    {
        Node node;
        node.function = GpuBackend::object_of<void*>(launch.kernel);
        node.counts = {launch.counts[2], launch.counts[1], launch.counts[0]};
        node.sizes = {launch.sizes[2], launch.sizes[1], launch.sizes[0]};
        node.shared_bytes = launch.dynamic_local_size;
        node.extra = argument.extra();
        return node;
    }

    /// @brief Returns @p set as a node.
    template <typename Node>
    [[nodiscard]] Node set_node(const GpuBackend::ByteSet& set) noexcept
    {
        Node node;
        node.destination = address_of<decltype(node.destination)>(set.destination);
        node.value = set.pattern.bits;
        node.element_size = set.pattern.size;
        node.width = set.count;
        return node;
    }
} // namespace SushiSYCL::CudaInterface

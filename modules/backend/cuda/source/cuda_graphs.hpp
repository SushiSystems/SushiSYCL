/**************************************************************************/
/* cuda_graphs.hpp                                                        */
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
 * @file cuda_graphs.hpp
 * @brief Declares CudaGraphs, which builds, updates and launches the graphs of CUDA.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <memory>
#include <span>

#include <SushiSYCL/gpu_driver/node_graph_calls.hpp>

#include "cuda_open_device.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Calls the graph functions of CUDA for one device.
    class CudaGraphs final : public GpuBackend::NodeGraphCalls
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit CudaGraphs(std::shared_ptr<const CudaOpenDevice> device) noexcept;

            [[nodiscard]] Result<GpuBackend::GraphHandle> create_graph() override;
            void destroy_graph(GpuBackend::GraphHandle graph) noexcept override;
            [[nodiscard]] Result<GpuBackend::NodeHandle>
            add_node(GpuBackend::GraphHandle graph, const GpuBackend::DriverCommand& command,
                     std::span<const GpuBackend::NodeHandle> earlier) override;
            [[nodiscard]] Result<GpuBackend::GraphLaunchHandle>
            prepare(GpuBackend::GraphHandle graph) override;
            void destroy_launch(GpuBackend::GraphLaunchHandle launch) noexcept override;
            [[nodiscard]] bool can_replace(const GpuBackend::DriverCommand& now,
                                           const GpuBackend::DriverCommand& next) override;
            Status replace(GpuBackend::GraphLaunchHandle launch, GpuBackend::NodeHandle node,
                           const GpuBackend::DriverCommand& command) override;
            Status launch(GpuBackend::GraphLaunchHandle launch,
                          GpuBackend::StreamHandle stream) override;

        private:
            std::shared_ptr<const CudaOpenDevice> device_;
    };
} // namespace SushiSYCL::CudaBackend

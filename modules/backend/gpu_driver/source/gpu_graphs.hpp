/**************************************************************************/
/* gpu_graphs.hpp                                                         */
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
 * @file gpu_graphs.hpp
 * @brief Declares GpuGraphs, which builds the graphs of the runtime with a GPU's driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/gpu_driver/command_calls.hpp>
#include <SushiSYCL/gpu_driver/graph_calls.hpp>
#include <SushiSYCL/graph/graph_capability.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Turns graphs of the runtime into graphs of the driver.
    class GpuGraphs final : public Runtime::GraphCapability
    {
        public:
            /// @brief Builds with @p graphs for the device of @p commands; both outlive the object.
            GpuGraphs(GraphCalls& graphs, const CommandCalls& commands) noexcept;

            [[nodiscard]] Result<std::unique_ptr<Runtime::ExecutableGraph>>
            build(const Runtime::Graph& graph) override;

        private:
            GraphCalls& graphs_;
            const CommandCalls& commands_;
    };
} // namespace SushiSYCL::GpuBackend

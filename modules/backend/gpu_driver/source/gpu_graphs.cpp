/**************************************************************************/
/* gpu_graphs.cpp                                                         */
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
 * @file gpu_graphs.cpp
 * @brief Implements GpuGraphs.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_graphs.hpp"

#include <new>
#include <utility>

#include "gpu_stream.hpp"
#include "lowered_graph.hpp"

namespace SushiSYCL::GpuBackend
{
    namespace
    {
        /// @brief Owns the commands of a graph and what the driver made of them.
        class GpuGraph final : public Runtime::ExecutableGraph
        {
            public:
                /// @brief Takes over @p built, which runs @p commands on a device with @p limits.
                GpuGraph(const Runtime::GridLimits& limits,
                         std::unique_ptr<const DriverGraph> commands,
                         std::unique_ptr<BuiltGraph> built) noexcept
                    : limits_(limits), commands_(std::move(commands)), built_(std::move(built))
                {
                }

                Status launch(Runtime::Stream& stream) override
                {
                    const Result<StreamHandle> lane = driver_stream_of(stream);
                    return lane ? built_->launch(lane.value()) : lane.status();
                }

                [[nodiscard]] Result<Runtime::UpdateOutcome>
                update(const Runtime::Graph& graph) override
                {
                    Result<DriverGraph> lowered = lowered_graph(graph, limits_);
                    if (!lowered)
                    {
                        return lowered.status();
                    }
                    // Rows that lie otherwise can take another number of commands.
                    if (lowered.value().edges != commands_->edges ||
                        lowered.value().nodes.size() != commands_->nodes.size())
                    {
                        return Runtime::UpdateOutcome::Untaken;
                    }
                    auto next = std::make_unique<const DriverGraph>(std::move(lowered).value());
                    const Runtime::UpdateOutcome outcome = built_->update(*commands_, *next);
                    if (outcome == Runtime::UpdateOutcome::Taken)
                    {
                        commands_ = std::move(next);
                    }
                    return outcome;
                }

            private:
                Runtime::GridLimits limits_;
                std::unique_ptr<const DriverGraph> commands_;
                std::unique_ptr<BuiltGraph> built_;
        };
    } // namespace

    GpuGraphs::GpuGraphs(GraphCalls& graphs, const CommandCalls& commands) noexcept
        : graphs_(graphs), commands_(commands)
    {
    }

    Result<std::unique_ptr<Runtime::ExecutableGraph>> GpuGraphs::build(const Runtime::Graph& graph)
    {
        const Runtime::GridLimits limits = commands_.grid_limits();
        Result<DriverGraph> lowered = lowered_graph(graph, limits);
        if (!lowered)
        {
            return lowered.status();
        }
        auto commands = std::make_unique<const DriverGraph>(std::move(lowered).value());
        Result<std::unique_ptr<BuiltGraph>> built = graphs_.build(*commands);
        if (!built)
        {
            return built.status();
        }
        return std::unique_ptr<Runtime::ExecutableGraph>(
            std::make_unique<GpuGraph>(limits, std::move(commands), std::move(built).value()));
    }
} // namespace SushiSYCL::GpuBackend

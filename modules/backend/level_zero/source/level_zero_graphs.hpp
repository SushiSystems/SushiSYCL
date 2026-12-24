/**************************************************************************/
/* level_zero_graphs.hpp                                                  */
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
 * @file level_zero_graphs.hpp
 * @brief Declares LevelZeroGraphs, which runs a graph as a command list that was filled before.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstdint>
#include <memory>

#include <SushiSYCL/gpu_driver/graph_calls.hpp>

#include "level_zero_context.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Builds graphs whose nodes run one after the other, in the order of the graph.
    /// @pre The driver has the extension that runs filled lists.
    class LevelZeroGraphs final : public GpuBackend::GraphCalls
    {
        public:
            /// @brief Builds for the engines @p queue_group of @p device in @p context.
            LevelZeroGraphs(std::shared_ptr<LevelZeroContext> context, void* device,
                            std::uint32_t queue_group) noexcept;

            [[nodiscard]] Result<std::unique_ptr<GpuBackend::BuiltGraph>>
            build(const GpuBackend::DriverGraph& graph) override;

        private:
            std::shared_ptr<LevelZeroContext> context_;
            void* device_;
            std::uint32_t queue_group_;
    };
} // namespace SushiSYCL::LevelZeroBackend

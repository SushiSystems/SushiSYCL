/**************************************************************************/
/* lowered_graph.hpp                                                      */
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
 * @file lowered_graph.hpp
 * @brief Turns a graph of the runtime into one a driver takes.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/gpu_driver/driver_graph.hpp>
#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/launch_groups/launch_groups.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::GpuBackend
{
    /**
     * @brief Returns @p graph in commands of a driver.
     *
     * A copy the driver has no single command for becomes nodes one behind the other, and a command
     * without work a node without one. The kernel objects stay those of @p graph.
     * @return The failure of a launch over @p limits.
     */
    [[nodiscard]] Result<DriverGraph> lowered_graph(const Runtime::Graph& graph,
                                                    const Runtime::GridLimits& limits);
} // namespace SushiSYCL::GpuBackend

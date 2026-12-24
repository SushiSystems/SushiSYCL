/**************************************************************************/
/* node_graph_calls.cpp                                                   */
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
 * @file node_graph_calls.cpp
 * @brief Implements how the drivers that take a graph node by node build one.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/node_graph_calls.hpp>

#include "node_graph.hpp"

namespace SushiSYCL::GpuBackend
{
    Result<std::unique_ptr<BuiltGraph>> NodeGraphCalls::build(const DriverGraph& graph)
    {
        return NodeGraph::build(*this, graph);
    }
} // namespace SushiSYCL::GpuBackend

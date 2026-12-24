/**************************************************************************/
/* executable_graph.cpp                                                   */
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
 * @file executable_graph.cpp
 * @brief Chooses the form of a graph for a device.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#include <SushiSYCL/graph/executable_graph.hpp>

#include <SushiSYCL/graph/graph_capability.hpp>
#include <SushiSYCL/graph/replayed_graph.hpp>

namespace SushiSYCL::Runtime
{
    Result<std::unique_ptr<ExecutableGraph>> build_executable(Context& context, const Graph& graph)
    {
        if (auto* const native = context.capability<GraphCapability>())
        {
            return native->build(graph);
        }
        return std::unique_ptr<ExecutableGraph>(std::make_unique<ReplayedGraph>(graph));
    }
} // namespace SushiSYCL::Runtime

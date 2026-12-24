/**************************************************************************/
/* graph_launch_command.hpp                                               */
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
 * @file graph_launch_command.hpp
 * @brief Declares GraphLaunchCommand, which gives a whole graph to a stream.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/graph/executable_graph.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Launches a graph and keeps it as long as a queue holds the command.
     *
     * Whoever has the only share of the graph therefore knows that every stream has got its launches.
     */
    struct GraphLaunchCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            std::shared_ptr<ExecutableGraph> graph; /**< Is launched. */

            /// @brief Gives the graph to @p stream.
            Status run(Stream& stream) const
            {
                return graph->launch(stream);
            }

            /// @brief Returns a command with a share of its own.
            [[nodiscard]] GraphLaunchCommand held() const
            {
                return *this;
            }
    };
} // namespace SushiSYCL::Runtime

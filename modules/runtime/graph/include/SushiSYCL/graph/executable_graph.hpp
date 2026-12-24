/**************************************************************************/
/* executable_graph.hpp                                                   */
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
 * @file executable_graph.hpp
 * @brief Declares ExecutableGraph, what a device launches as one command.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/graph/update_outcome.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Holds a graph in the form a device launches; one thread at a time calls it.
     *
     * A launch starts only after the one before it has ended, which the caller sees to. No launch
     * is under way when the object ends.
     */
    class ExecutableGraph
    {
        public:
            virtual ~ExecutableGraph() = default;

            /// @brief Gives every node to @p stream as one command.
            virtual Status launch(Stream& stream) = 0;

            /**
             * @brief Takes the commands of @p graph for the launches that follow; those given
             *        already keep theirs.
             *
             * @pre @p graph has the topology of the one before and outlives this or the next update.
             * @return What became of this one, or why the device takes the commands in no object; then
             *         this one is as it was.
             */
            [[nodiscard]] virtual Result<UpdateOutcome> update(const Graph& graph) = 0;
    };

    /**
     * @brief Returns @p graph in the best form the device of @p context has.
     *
     * A backend without graphs of its own gets the nodes one by one at every launch.
     * @pre @p graph outlives the result or its next update.
     */
    [[nodiscard]] Result<std::unique_ptr<ExecutableGraph>> build_executable(Context& context,
                                                                            const Graph& graph);
} // namespace SushiSYCL::Runtime

/**************************************************************************/
/* graph_calls.hpp                                                        */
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
 * @file graph_calls.hpp
 * @brief Declares GraphCalls, by which a driver runs a whole graph at once.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/gpu_driver/driver_graph.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/graph/update_outcome.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Is a graph the driver has; one thread at a time calls it.
    class BuiltGraph
    {
        public:
            virtual ~BuiltGraph() = default;

            /// @brief Gives every node to @p stream as one command, which starts only after the
            /// launch before has ended.
            virtual Status launch(StreamHandle stream) = 0;

            /**
             * @brief Lets the launches that follow run @p next in place of @p now.
             *
             * @pre Both have the same edges and @p now is what they run so far. @p next outlives
             *      the object or its next update.
             */
            [[nodiscard]] virtual Runtime::UpdateOutcome update(const DriverGraph& now,
                                                                const DriverGraph& next) = 0;
    };

    /// @brief Builds graphs for one device; any thread may call it.
    class GraphCalls
    {
        public:
            virtual ~GraphCalls() = default;

            /// @brief Hands @p graph to the driver.
            /// @pre @p graph outlives the result or its next update.
            [[nodiscard]] virtual Result<std::unique_ptr<BuiltGraph>>
            build(const DriverGraph& graph) = 0;
    };
} // namespace SushiSYCL::GpuBackend

/**************************************************************************/
/* open_graph.hpp                                                         */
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
 * @file open_graph.hpp
 * @brief Declares OpenGraph, a graph that several queues may add to.
 * @author Mustafa Garip
 * @see modules/api/graph_recording/README.md
 */

#pragma once

#include <cstdint>
#include <mutex>

#include <SushiSYCL/graph/graph.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds a graph that still gets nodes, and a number no other graph of the process has;
    /// any thread may call it.
    class OpenGraph final
    {
        public:
            /// @brief Holds an empty graph.
            OpenGraph() noexcept;

            OpenGraph(const OpenGraph&) = delete;
            OpenGraph& operator=(const OpenGraph&) = delete;
            OpenGraph(OpenGraph&&) = delete;
            OpenGraph& operator=(OpenGraph&&) = delete;
            ~OpenGraph() = default;

            /// @brief Returns the number, which leaves the highest bit free.
            [[nodiscard]] std::uint32_t number() const noexcept;

            /// @brief Returns what @p change returns for the graph, which no other thread uses
            /// meanwhile.
            template <typename Change>
            auto change(const Change& change)
            {
                const std::scoped_lock lock(mutex_);
                return change(graph_);
            }

            /// @brief Returns the graph as it is now.
            [[nodiscard]] Runtime::Graph copy() const;

        private:
            const std::uint32_t number_;
            mutable std::mutex mutex_;
            Runtime::Graph graph_;
    };
} // namespace SushiSYCL::Api

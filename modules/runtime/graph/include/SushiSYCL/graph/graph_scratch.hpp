/**************************************************************************/
/* graph_scratch.hpp                                                      */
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
 * @file graph_scratch.hpp
 * @brief Declares GraphScratch, the memory the kernels of one executable graph borrow.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    class UsmHeap;

    /// @brief Owns the memory the kernels of a graph borrow, a block for each, as they may run at
    /// once.
    class GraphScratch final
    {
        public:
            /**
             * @brief Allocates what the kernels of @p graph borrow and writes it into their objects.
             *
             * It waits until the counters are 0. A graph whose kernels borrow nothing costs nothing.
             *
             * @param heap Allocates in @p context and outlives the result.
             */
            [[nodiscard]] static Result<GraphScratch> lend_to(Graph& graph, Context& context,
                                                              UsmHeap& heap);

            GraphScratch(const GraphScratch&) = delete;
            GraphScratch& operator=(const GraphScratch&) = delete;
            GraphScratch(GraphScratch&& other) noexcept;
            GraphScratch& operator=(GraphScratch&&) = delete;

            /// @brief Frees the memory.
            /// @pre No launch of the graph is under way.
            ~GraphScratch();

            /// @brief Returns whether the kernels borrow nothing.
            [[nodiscard]] bool is_empty() const noexcept;

        private:
            /// @brief Takes over @p memory of @p heap, or holds none.
            GraphScratch(UsmHeap& heap, void* memory) noexcept;

            UsmHeap& heap_;
            void* memory_;
    };
} // namespace SushiSYCL::Runtime
